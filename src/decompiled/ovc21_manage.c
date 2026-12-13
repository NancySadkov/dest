/*
 * ovc21_manage.c - recovered from STRONG.EXE
 * memory block: OVC21_manage.c
 * range: 4d05:0000 - 4d05:381f
 * functions: 43
 */
#include "recovered.h"


/* 4d05:0000 */

/* Builds MenuItemEnabled: partySlot -> leader index for the active leaders, 0xff elsewhere. */

void __cdecl16far manage_mapPartySlots(void)

{
  int slot;                 /* 0 .. 5, the party slot being cleared */
  int leaderIdx;            /* 0 .. GLeaderCount, the leader being placed */
  
  for (slot = 0; slot < 5; slot = slot + 1) {
    ((uint8_t *)MenuItemEnabled)[slot] = 0xff;
  }
  for (leaderIdx = 0; leaderIdx < (int)(uint)GLeaderCount; leaderIdx = leaderIdx + 1) {
    if (((GLeaderSheets[leaderIdx])->active != '\0') &&
       ((GLeaderSheets[leaderIdx])->partySlot != -1)) {
      ((uint8_t *)MenuItemEnabled)[(GLeaderSheets[leaderIdx])->partySlot] =
           (uint8_t)leaderIdx;
    }
  }
  return;
}



/* 4d05:0081 */

/* Opens the talk window: sets ScreenMode, installs the talkwin9 palette, fills the panel and blits
   the three window cuts. */

void __cdecl16far manage_openTalkWindow(void)

{
  uint16_t dxVal;         /* the value the image carries in DX */
  far_t gfx;
  far_t gfx_00;
  far_t gfx_01;
  far_t handle;
  uint8_t palette;
  stg_tmp_t *palRec;
  
  mapViewActive = 0xff;
  ScreenMode = 1;
  handle.seg = talkwin9Cut5Seg;
  handle.ofs = talkwin9Cut5Ofs;
  palRec = stshLoadGfx(handle);
  calcSeasonPalette(palRec->cmap,dxVal,&palette,_SS,0,0);
  driver_fillRect(0xc,7,0xde,0x96,0xec,0xa000,0,0,0,0,0);
  vgaSetPalette8bit(&palette,0);
  gfx.seg = talkwin9Cut1Seg;
  gfx.ofs = talkwin9Cut1Ofs;
  blitGfxRect(gfx,0,0,(brect_t *)(BlitRects + 1),0x10,true,0,0,0,0,0,0);
  gfx_00.seg = talkwin9Cut2Seg;
  gfx_00.ofs = talkwin9Cut2Ofs;
  blitGfxRect(gfx_00,0,0,(brect_t *)(BlitRects + 1),0x10,true,0,0,0,0,0,0);
  gfx_01.seg = talkwin9Cut3Seg;
  gfx_01.ofs = talkwin9Cut3Ofs;
  blitGfxRect(gfx_01,0,0,(brect_t *)(BlitRects + 1),0x10,true,0,0,0,0,0,0);
  return;
}



/* 4d05:0166 */

/* Blits the talkwin9Cut1 window graphic at the origin, clipped by panelClipRect. */

void __cdecl16far manage_blitTalkWindow(void)

{
  far_t gfx;
  far_t dst;
  uint8_t rect;
  
  dst.seg = _SS;
  dst.ofs = (uint16_t)&rect;
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x2410493b))).ofs, (10));
  gfx.seg = talkwin9Cut1Seg;
  gfx.ofs = talkwin9Cut1Ofs;
  blitGfxRect(gfx,0,0,(brect_t *)&rect,(uint8_t)_SS,true,0,0,0,0,0,0);
  return;
}



/* 4d05:01a3 */

/* Rolls count dice of the given number of sides and returns the sum. */

char __cdecl16far manage_rollDice(char count,char sides)

{
  uint16_t rollRes;         /* ovr_randBelow's roll */
  undefined1 total;         /* the accumulated dice total */
  
  total = '\0';
  while (count != '\0') {
    rollRes = randBelow((uint)(byte)sides,0);
    total = (char)rollRes + total + '\x01';
    count = count + -1;
  }
  return total;
}



/* 4d05:01d4 */

/* Rolls the six stats (3d6 + randBelow(4), capped at 18) and marks statMask bit 5. */

void __cdecl16far manage_rollStats(char_sheet_t *sheet,uint16_t arg2)

{
  char diceRoll;
  uint16_t randIdx;
  byte statSlot;             /* 0 .. 6, the stat being rolled */
  
  for (statSlot = 0; statSlot < 6; statSlot = statSlot + 1) {
    diceRoll = manage_rollDice('\x03','\x06');
    randIdx = randBelow(4,0);
    sheet->stats[statSlot] = diceRoll + (char)randIdx;
    if (0x11 < sheet->stats[statSlot]) {
      sheet->stats[statSlot] = 0x12;
    }
  }
  sheet->statMask = sheet->statMask | 0x20;
  return;
}



/* 4d05:023a */

/* [R7] body shape: compute */

char * __cdecl16far manage_compute1(int n,uint16_t arg2)

{
  int lastDigit;
  char *ordSuffix;           /* "st", "nd", "rd" or "th" */
  
  lastDigit = n % 10;
  if ((lastDigit == 1) && (n != 0xb)) {
    ordSuffix = (char *)"st";
  }
  else if ((lastDigit == 2) && (n != 0xc)) {
    ordSuffix = (char *)"nd";
  }
  else if ((lastDigit == 3) && (n != 0xd)) {
    ordSuffix = (char *)"rd";
  }
  else {
    ordSuffix = (char *)"th";
  }
  return ordSuffix;
}



/* 4d05:029d */

/* [R7] body shape: compute */

byte __cdecl16far manage_compute2(char_sheet_t far *sheet)

{
  byte result;
  
  if ((sheet->cls == 4) && (0xc < sheet->race)) {
    result = 0xc;
  }
  else if ((sheet->cls == 5) && (10 < sheet->race)) {
    result = 10;
  }
  else if ((sheet->cls == 6) && (8 < sheet->race)) {
    result = 8;
  }
  else {
    result = sheet->race;
  }
  return result;
}



/* 4d05:02f1 */

/* [R7] body shape: compute */

byte __cdecl16far manage_compute3(char_sheet_t far *sheet)

{
  byte result;
  
  if ((sheet->cls == 4) && (0xb < sheet->race)) {
    result = 1;
  }
  else if ((sheet->cls == 5) && (9 < sheet->race)) {
    result = 1;
  }
  else if ((sheet->cls == 6) && (7 < sheet->race)) {
    result = 1;
  }
  else {
    result = 0;
  }
  return result;
}



/* 4d05:0340 */

/* [R7] body shape: compute */

byte __cdecl16far manage_compute4(char_sheet_t far *sheet)

{
  byte result;
  
  if ((sheet->cls == 4) && (0xb < sheet->race)) {
    result = sheet->race + 0x37;
  }
  else if ((sheet->cls == 5) && (9 < sheet->race)) {
    result = sheet->race + 0x39;
  }
  else if ((sheet->cls == 6) && (7 < sheet->race)) {
    result = sheet->race + 0x39;
  }
  else {
    result = 0x30;
  }
  return result;
}



/* 4d05:03a4 */

/* Returns the player title for a character sheet from GPlayerTitles (indexed by gender and class).
    */

/* 4d05:03a4 reads only [bp+6]/[bp+8] - the far pointer sheet - and returns the label through
   DX:AX.  The ellipsis was residue: the two recovered call sites passed the live AH/DX leftovers
   as extra arguments, while the other two passed the single far pointer. */

void * __cdecl16far manage_playerTitle(char_sheet_t far *sheet)

{
  char *labelStr;           /* the title or stat label, which the function returns */
  far_t dst;
  uint8_t titlesMap;
  
  dst.seg = _SS;
  dst.ofs = (uint16_t)&titlesMap;
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x241049a5))).ofs, (56));
  if (sheet->cls == 0xff) {
    labelStr = (char *)0x28c75;
  }
  else if (sheet->titleIndex == 0) {
    if ((sheet->race < 9) && ((sheet->cls != 6 || (sheet->race < 8)))) {
      labelStr = (char *)0x28c75;
    }
    else {
      labelStr = *(char **)(&titlesMap + (uint)sheet->cls * 8 + (uint)sheet->gender * 4);
    }
  }
  else {
    labelStr = (char *)((far_t *)(GStatsLabels + 4) +
                     (uint)sheet->gender + (uint)sheet->titleIndex * 2)->ofs;
  }
  return labelStr;
}



/* 4d05:044e */

/* [R6] touches GLeaderCount */

uint __cdecl16far manage_meanPopularity(void)

{
  /* Re-derived: the mean popularity of the active leaders whose sheet +0x3f byte is clear,
     or 0 when there are none. */
  byte activeCount;
  int leaderIdx;
  uint sum;

  sum = 0;
  activeCount = 0;
  for (leaderIdx = 0; leaderIdx < (int)(uint)GLeaderCount; leaderIdx = leaderIdx + 1) {
    if (((GLeaderSheets[leaderIdx])->active != '\0') &&
       (*((char far *)GLeaderSheets[leaderIdx] + 0x3f) == '\0')) {
      sum = sum + (GLeaderSheets[leaderIdx])->popularity;
      activeCount = activeCount + 1;
    }
  }
  if (activeCount != 0) {
    sum = sum / activeCount;
  }
  return sum;
}



/* 4d05:04c6 */

/* Right-aligns text at x (TextBlitX = x - text width) and blits it with Font02. */

void __cdecl16far manage_blitLabelRight(char far *text,int x)

{
  int textW;                /* ovr_font_textWidth's result */
  
  textW = font_textWidth((char *)text,(char *)CONCAT22(Font02.ofs,(*(uint16_t *)((uint8_t *)&(text) + 2))),Font02.seg,0,0);
  TextBlitX = x - textW;
  blitLabel((char *)text,(uint8_t *)CONCAT22(Font02.ofs,(*(uint16_t *)((uint8_t *)&(text) + 2))),Font02.seg,0xde,0x50);
  return;
}



/* 4d05:0519 */

/* [R4] calls ovr_blitLabel */

void __cdecl16far manage_drawLabelEndingAt(char far *text,int x,uint16_t colour)

{
  int textW;                /* ovr_font_textWidth's result */
  undefined1 argA;          /* the caller's trailing byte */
  
  textW = font_textWidth((char *)text,(char *)CONCAT22(Font02.ofs,(*(uint16_t *)((uint8_t *)&(text) + 2))),Font02.seg,0,0);
  TextBlitX = x - textW;
  blitLabel((char *)text,(uint8_t *)CONCAT22(Font02.ofs,(*(uint16_t *)((uint8_t *)&(text) + 2))),Font02.seg,0xde,
                CONCAT11(0x24,argA));
  return;
}



/* 4d05:056e */

/* [R4] calls litoa10 */

void __cdecl16far manage_drawStatPanel(char_sheet_t far *sheet)

{
  char xOffset;
  char difficulty;
  void *titleWord;
  char *textPtr;
  uint16_t diffValue;
  uint16_t dsSegment;
  uint leaderCount;
  uint8_t *dxOfs;           /* the offset half the image holds in DX at entry */
  int signWord;
  char_sheet_t *sheet_00;
  int statIndex;
  int titleResult;
  int classOfs;
  int statValue;
  int promotableCount;
  uint16_t textY;
  uint16_t fontOfs;
  char *sheetWord;
  char *labelText;
  uint16_t fontSegment;
  undefined1 loByte;
  uint8_t attr;
  undefined1 hiByte;
  char textBuf [120];
  uint8_t msg;
  byte statMask;
  byte firstLeader;
  int textWidth;
  
  sheetWord = (char *)((ulong)sheet >> 0x10);
  sheet_00 = (char_sheet_t *)sheet;
  statMask = sheet_00->statMask;
  if ((statMask & 0x20) != 0) {
    textY = 0x1b;
    for (statIndex = 0; statIndex < 6; statIndex = statIndex + 1) {
      TextBlitX = 0x15;
      TextBlitY = textY;
      blitLabel((char *)((far_t *)GStatsLabels + statIndex)->ofs,
                    (uint8_t *)
                    CONCAT22(Font02.ofs,
                             (uint8_t *)*(uint16_t near *)((int)&GStatsLabels[0].seg + statIndex * 4)),
                    Font02.seg,0xde,0xde,0xe0);
      stsprintf((char *)&msg,(char *)CONCAT22(0x4cd1,_SS),
                    (char *)(ulong)CONCAT12(sheet_00->stats[statIndex],0x2410),0x10);
      manage_blitLabelRight
                ((char *)CONCAT13((char)((uint)_SS >> 8),CONCAT12((char)_SS,&msg)),0x31);
      textY = textY + 10;
    }
  }
  TextBlitY = 0xc;
  if ((statMask & 2) != 0) {
    TextBlitX = 0x15;
    loByte = (undefined1)Font02.ofs;
    hiByte = (undefined1)(Font02.ofs >> 8);
    textPtr = manage_playerTitle(sheet_00);
    textWidth = font_textWidth(textPtr,(char *)CONCAT13(hiByte,CONCAT12(loByte,dxOfs)),0,0,0);
    loByte = 0x50;
    attr = 0xde;
    xOffset = (char)(0x7d - textWidth);
    fontOfs = Font02.ofs;
    fontSegment = Font02.seg;
    titleResult = ovc45_compute9((char *)&msg,(char *)CONCAT22(sheet_00,_SS),
                               (char *)CONCAT22(Font02.ofs,sheetWord),Font02.seg,xOffset,xOffset,3);
    titleWord = manage_playerTitle(sheet_00);
    textPtr = stsprintf(textBuf,(char *)CONCAT22(0x4cd4,_SS),
                           (char *)CONCAT22(titleWord,(char *)0x26510),dxOfs);
    blitLabel(textPtr,(uint8_t *)CONCAT22(fontOfs,dxOfs),fontSegment,attr,attr,loByte);
  }
  if ((statMask & 4) != 0) {
    loByte = 0x50;
    attr = 0xde;
    fontOfs = Font02.ofs;
    fontSegment = Font02.seg;
    textPtr = fmVsprintf("%s ",(char *)CONCAT22(*(uint16_t near *)((int)&GAlignmentsNames[0].seg +
                                                    (uint)sheet_00->alignment * 4),
                                                   (char *)((far_t *)GAlignmentsNames +
                                                           sheet_00->alignment)->ofs));
    blitLabel(textPtr,(uint8_t *)CONCAT22(fontOfs,dxOfs),fontSegment,attr,attr,loByte);
  }
  if ((statMask & 1) != 0) {
    loByte = 0x50;
    attr = 0xde;
    classOfs = (uint)sheet_00->cls * 4;
    dxOfs = (uint8_t *)((char *)0x26510);
    fontOfs = Font02.ofs;
    fontSegment = Font02.seg;
    textPtr = fmVsprintf("%s",(char *)CONCAT22(*(uint16_t *)(classOfs + 0xed),
                                                  (char *)*(uint16_t *)(classOfs + 0xeb)));
    blitLabel(textPtr,(uint8_t *)CONCAT22(fontOfs,dxOfs),fontSegment,attr,attr,loByte);
  }
  TextBlitY = TextBlitY + 10;
  if (((statMask & 0x40) != 0) || (DebugVerbose != false)) {
    TextBlitX = 0x37;
    blitLabel((char *)(char *)(dgroupStrings_4B6F + 0x173),(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                  Font02.seg,0xde,0xde,0xe0);
    loByte = 0x7d;
    hiByte = 0;
    textPtr = stsprintf((char *)&msg,(char *)CONCAT22(0x4cd1,_SS),
                           (char *)CONCAT13((char)((uint)sheet_00->population >> 8),
                                            CONCAT12((char)sheet_00->population,0x2410)));
    manage_blitLabelRight
              ((char *)CONCAT13((char)((uint)dxOfs >> 8),CONCAT12((char)dxOfs,textPtr)),
               CONCAT11(hiByte,loByte));
    TextBlitX = 0x82;
    ovc22_textRingProt(sheet_00->charIndex);
    blitLabel((char *)(char *)(dgroupStrings_4B6F + 0x17E),(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                  Font02.seg,0xde,0xde,0xe0);
    loByte = 0xdc;
    hiByte = 0;
    textPtr = litoa10(textBuf,(long)CONCAT22(sheet_00->foodProd,_SS));
    manage_blitLabelRight
              ((char *)CONCAT13((char)((uint)dxOfs >> 8),CONCAT12((char)dxOfs,textPtr)),
               CONCAT11(hiByte,loByte));
    TextBlitY = TextBlitY + 10;
    TextBlitX = 0x82;
    blitLabel((char *)(char *)(dgroupStrings_4B6F + 0x189),(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                  Font02.seg,0xde,0xde,0xe0);
    loByte = 0xdc;
    hiByte = 0;
    textPtr = litoa10(textBuf,(long)CONCAT22((int)sheet_00->foodStored,_SS));
    manage_blitLabelRight
              ((char *)CONCAT13((char)((uint)dxOfs >> 8),CONCAT12((char)dxOfs,textPtr)),
               CONCAT11(hiByte,loByte));
    TextBlitY = TextBlitY + 10;
    TextBlitX = 0x37;
    blitLabel((char *)"Housing",(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                  Font02.seg,0xde,0xde,0xe0);
    loByte = 0x7d;
    hiByte = 0;
    textPtr = stsprintf((char *)&msg,(char *)CONCAT22(0x4cd1,_SS),
                           (char *)CONCAT13((char)((uint)sheet_00->housing >> 8),
                                            CONCAT12((char)sheet_00->housing,0x2410)));
    manage_blitLabelRight
              ((char *)CONCAT13((char)((uint)dxOfs >> 8),CONCAT12((char)dxOfs,textPtr)),
               CONCAT11(hiByte,loByte));
    TextBlitX = 0x82;
    blitLabel((char *)(char *)(dgroupStrings_4B6F + 0x19D),(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                  Font02.seg,0xde,0xde,0xe0);
    loByte = 0xdc;
    hiByte = 0;
    textPtr = litoa10(textBuf,(long)CONCAT22((int)sheet_00->foodStorage,_SS));
    manage_blitLabelRight
              ((char *)CONCAT13((char)((uint)dxOfs >> 8),CONCAT12((char)dxOfs,textPtr)),
               CONCAT11(hiByte,loByte));
    TextBlitY = TextBlitY + 0xf;
    if (sheet_00->maxTrade != 0) {
      TextBlitX = 0x37;
      if (sheet_00->foodSold < 0) {
        blitLabel((char *)(char *)(dgroupStrings_4B6F + 0x1B6),(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                      Font02.seg,0xde,0xde,0xe0);
        loByte = 0x7d;
        hiByte = 0;
        statValue = -sheet_00->foodSold;
        signWord = statValue >> 0xf;
        textPtr = litoa10(textBuf,(long)CONCAT22(statValue,_SS));
        manage_blitLabelRight
                  ((char *)CONCAT13((char)((uint)signWord >> 8),CONCAT12((char)signWord,textPtr)),
                   CONCAT11(hiByte,loByte));
      }
      else {
        blitLabel((char *)(char *)(dgroupStrings_4B6F + 0x1AA),
                      (uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),Font02.seg,0xde,0xde
                      ,0xe0);
        loByte = 0x7d;
        hiByte = 0;
        statValue = sheet_00->foodSold;
        signWord = statValue >> 0xf;
        textPtr = litoa10(textBuf,(long)CONCAT22(statValue,_SS));
        manage_blitLabelRight
                  ((char *)CONCAT13((char)((uint)signWord >> 8),CONCAT12((char)signWord,textPtr)),
                   CONCAT11(hiByte,loByte));
      }
      TextBlitX = 0x82;
      blitLabel((char *)(char *)(dgroupStrings_4B6F + 0x1C0),(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                    Font02.seg,0xde,0xde,0xe0);
      loByte = 0xdc;
      hiByte = 0;
      textPtr = litoa10(textBuf,(long)CONCAT22(sheet_00->maxTrade,_SS));
      manage_blitLabelRight
                ((char *)CONCAT13((char)((uint)signWord >> 8),CONCAT12((char)signWord,textPtr)),
                 CONCAT11(hiByte,loByte));
    }
    TextBlitY = TextBlitY + 0xf;
    TextBlitX = 0x37;
    blitLabel((char *)"Income",(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                  Font02.seg,0xde,0xde,0xe0);
    loByte = 0xdc;
    hiByte = 0;
    statValue = sheet_00->income;
    signWord = statValue >> 0xf;
    textPtr = litoa10((char *)&msg,(long)CONCAT22(statValue,_SS));
    manage_blitLabelRight
              ((char *)CONCAT13((char)((uint)signWord >> 8),CONCAT12((char)signWord,textPtr)),
               CONCAT11(hiByte,loByte));
    TextBlitY = TextBlitY + 10;
    TextBlitX = 0x37;
    blitLabel((char *)"Gold",(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                  Font02.seg,0xde,0xde,0xe0);
    loByte = 0xdc;
    hiByte = 0;
    textPtr = litoa10((char *)&msg,(long)CONCAT22((int)sheet_00->gold,_SS));
    manage_blitLabelRight
              ((char *)CONCAT13((char)((uint)signWord >> 8),CONCAT12((char)signWord,textPtr)),
               CONCAT11(hiByte,loByte));
    TextBlitY = TextBlitY + 10;
    TextBlitX = 0x37;
    blitLabel((char *)(char *)(dgroupStrings_4B6F + 0x1D7),(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                  Font02.seg,0xde,0xde,0xe0);
    loByte = 0xdc;
    hiByte = 0;
    textPtr = litoa10((char *)&msg,(long)CONCAT22((int)sheet_00->vaultStorage,_SS));
    manage_blitLabelRight
              ((char *)CONCAT13((char)((uint)signWord >> 8),CONCAT12((char)signWord,textPtr)),
               CONCAT11(hiByte,loByte));
    TextBlitY = TextBlitY + 10;
    TextBlitX = 0x37;
    blitLabel((char *)(char *)(dgroupStrings_4B6F + 0x1E5),(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                  Font02.seg,0xde,0xde,0xe0);
    loByte = 0xdc;
    hiByte = 0;
    diffValue = ovc45_scaleTenth(sheet_00->charIndex,0,0);
    textPtr = litoa10(textBuf,(long)CONCAT22(diffValue,_SS));
    manage_blitLabelRight
              ((char *)CONCAT13((char)((uint)signWord >> 8),CONCAT12((char)signWord,textPtr)),
               CONCAT11(hiByte,loByte));
    TextBlitY = TextBlitY + 10;
    TextBlitX = 0x37;
    blitLabel((char *)(char *)(dgroupStrings_4B6F + 0x1F1),(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                  Font02.seg,0xde,0xde,0xe0);
    loByte = 0xdc;
    hiByte = 0;
    textPtr = litoa10(textBuf,(long)CONCAT22(GPopulationLo,_SS));
    manage_blitLabelRight
              ((char *)CONCAT13((char)((uint)signWord >> 8),CONCAT12((char)signWord,textPtr)),
               CONCAT11(hiByte,loByte));
    firstLeader = manage_findFirstLeader();
    TextBlitY = TextBlitY + 0xf;
    if (((sheet_00->titleIndex != 0) && (firstLeader != 0xff)) &&
       (dsSegment = _DS, (GLeaderSheets[firstLeader])->titleIndex < 9)) {
      manage_drawLabelEndingAt((char *)(dgroupStrings_4B6F + 0x1FD),0x7d,0xe0);
      manage_drawLabelEndingAt((char *)(dgroupStrings_4B6F + 0x208),0xdc,0xe0);
      TextBlitY = TextBlitY + 10;
      TextBlitX = 0x11;
      blitLabel((char *)"Current",(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                    Font02.seg,0xde,0xde,0xe0);
      loByte = 0x7d;
      hiByte = 0;
      leaderCount = manage_meanPopularity();
      labelText = stsprintf((char *)&msg,(char *)CONCAT22(0x4d8b,_SS),
                             (char *)CONCAT13((char)(leaderCount >> 8),CONCAT12((char)leaderCount,0x2410)));
      manage_blitLabelRight
                ((char *)CONCAT13((char)((uint)dsSegment >> 8),CONCAT12((char)dsSegment,labelText)),
                 CONCAT11(hiByte,loByte));
      loByte = 0xdc;
      hiByte = 0;
      labelText = stsprintf((char *)&msg,(char *)CONCAT22(0x4cd1,_SS),
                             (char *)CONCAT13((char)((uint)GPromotableCount >> 8),
                                              CONCAT12((char)GPromotableCount,0x2410)));
      manage_blitLabelRight
                ((char *)CONCAT13((char)((uint)dsSegment >> 8),CONCAT12((char)dsSegment,labelText)),
                 CONCAT11(hiByte,loByte));
      TextBlitY = TextBlitY + 10;
      TextBlitX = 0x11;
      blitLabel((char *)(char *)(dgroupStrings_4B6F + 0x221),(uint8_t *)CONCAT22(Font02.ofs,(char *)0x26510),
                    Font02.seg,0xde,0xde,0xe0);
      loByte = 0x7d;
      hiByte = 0;
      difficulty = season_getDifficulty();
      labelText = stsprintf((char *)&msg,(char *)CONCAT22(0x4d8b,_SS),
                             (char *)(ulong)CONCAT12(difficulty,0x2410));
      manage_blitLabelRight
                ((char *)CONCAT13((char)((uint)dsSegment >> 8),CONCAT12((char)dsSegment,labelText)),
                 CONCAT11(hiByte,loByte));
      loByte = 0xdc;
      hiByte = 0;
      promotableCount = season_promotableThreshold();
      labelText = stsprintf((char *)&msg,(char *)CONCAT22(0x4cd1,_SS),
                             (char *)CONCAT13((char)((uint)promotableCount >> 8),CONCAT12((char)promotableCount,0x2410))
                            );
      manage_blitLabelRight
                ((char *)CONCAT13((char)((uint)dsSegment >> 8),CONCAT12((char)dsSegment,labelText)),
                 CONCAT11(hiByte,loByte));
    }
  }
  return;
}



/* 4d05:0d7b */

/* Decides whether a class stat is offered in the abilities dialog: returns 1 when the stat is below
   18 and another of the first three stats is above 10. */

byte __cdecl16far manage_statSelectable(byte statIndex,char_sheet_t *sheet)

{
  byte slot;                /* 0 .. 3, the leader slot tested */
  int basePtr;              /* the leader array the stats are read from */
  
  if (*(byte *)(basePtr + (uint)statIndex + 0x29) < 0x12) {
    for (slot = 0; slot < 3; slot = slot + 1) {
      if ((10 < *(byte *)(basePtr + (uint)slot + 0x29)) && (statIndex != slot)) {
        return 1;
      }
    }
  }
  return 0;
}



/* 4d05:0dbe */
uint16_t __cdecl16far abilitiesDlg(char_sheet_t *sheet)

{
  uint16_t labelOfs;
  far_t dst;
  far_t dst_00;
  byte selectable;
  undefined1 extraout_AH;
  uint8_t *stat2Entry;
  char *inputResult;
  uint itemIndex;
  far_t entries;
  far_t entries_00;
  undefined1 ssLo;
  undefined1 ssHi;
  uint8_t menuItems;
  uint16_t entrySegs [7];
  char inputCode;
  byte itemCount;
  uint8_t statIndex;
  byte statChoices [5];
  uint8_t classStatMap2;
  uint8_t classStatMap1;
  
  ssLo = (undefined1)_SS;
  ssHi = (undefined1)(_SS >> 8);
  (*(uint8_t *)((uint8_t *)&(dst.seg))) = ssLo;
  dst.ofs = (uint16_t)&classStatMap1;
  (*(uint8_t *)((uint8_t *)&(dst.seg) + 1)) = ssHi;
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x241049dd))).ofs, (7));
  (*(uint8_t *)((uint8_t *)&(dst_00.seg))) = ssLo;
  dst_00.ofs = (uint16_t)&classStatMap2;
  (*(uint8_t *)((uint8_t *)&(dst_00.seg) + 1)) = ssHi;
  memcpy((char *)(dst_00).ofs, (char *)(far_from_u32((uint32_t)(0x241049e4))).ofs, (7));
  while( true ) {
    _fsetmem(MK_FP(_SS,&menuItems),0x10,0);
    entrySegs[0] = 0x2410;
    menuItems = 0x4d9b;
    itemCount = 1;
    selectable = manage_statSelectable
                      ((&classStatMap1)[((char_sheet_t *)sheet)->cls],
                       (char_sheet_t *)CONCAT22(0x4d9b,(*(uint16_t *)((uint8_t *)&(sheet) + 2))));
    if (selectable != 0) {
      statChoices[itemCount] = (&classStatMap1)[((char_sheet_t *)sheet)->cls];
      labelOfs = ((far_t far *)GStatsLabels + (&classStatMap1)[((char_sheet_t *)sheet)->cls])->ofs;
      itemIndex = (uint)itemCount;
      entrySegs[itemIndex * 2] =
           *(uint16_t near *)((int)&GStatsLabels[0].seg + (uint)(&classStatMap1)[((char_sheet_t *)sheet)->cls] * 4);
      *(uint16_t *)(&menuItems + itemIndex * 4) = labelOfs;
      itemCount = itemCount + 1;
    }
    stat2Entry = &classStatMap2 + ((char_sheet_t *)sheet)->cls;
    if (*stat2Entry != 0xff) {
      selectable = manage_statSelectable
                        ((&classStatMap2)[((char_sheet_t *)sheet)->cls],
                         (char_sheet_t *)CONCAT22(menuItems,(*(uint16_t *)((uint8_t *)&(sheet) + 2))));
      stat2Entry = (uint8_t *)CONCAT11(extraout_AH,selectable);
      if (selectable != 0) {
        statChoices[itemCount] = (&classStatMap2)[((char_sheet_t *)sheet)->cls];
        stat2Entry = (uint8_t *)
                 *(uint16_t near *)((int)&GStatsLabels[0].seg +
                  (uint)(&classStatMap2)[((char_sheet_t *)sheet)->cls] * 4);
        labelOfs = ((far_t far *)GStatsLabels + (&classStatMap2)[((char_sheet_t *)sheet)->cls])->ofs;
        itemIndex = (uint)itemCount;
        entrySegs[itemIndex * 2] =(uint16_t)( stat2Entry);
        *(uint16_t *)(&menuItems + itemIndex * 4) = labelOfs;
        itemCount = itemCount + 1;
      }
    }
    if (itemCount == 1) {
      return CONCAT11((char)((uint)stat2Entry >> 8),1);
    }
    drawString((char *)
                   (char *)(dgroupStrings_4B6F + 0x233)
                   ,0x2410,0x10);
    entries.seg = _SS;
    entries.ofs = (uint16_t)&menuItems;
    inputResult = uiInputText(entries,(uint)itemCount,far_from_u32((uint32_t)(0x0)),0x0,0);
    inputCode = (char)inputResult;
    if (inputCode == '\0') {
      return 0;
    }
    if (inputCode == '\x01') break;
    statChoices[0] = statChoices[((uint)inputResult & 0xff) - 1];
    drawString((char *)(char *)(dgroupStrings_4B6F + 0x299),0x2410,0x10);
    _fsetmem(MK_FP(_SS,&menuItems),0x10,0);
    entrySegs[0] = 0x2410;
    menuItems = 0x4e3a;
    itemCount = 1;
    for (statIndex = 0x0; statIndex < 3; statIndex = statIndex + 0x1) {
      if ((10 < ((char_sheet_t *)sheet)->stats[statIndex]) && (statChoices[0] != statIndex)) {
        statChoices[itemCount] = statIndex;
        labelOfs = ((far_t far *)GStatsLabels + statIndex)->ofs;
        itemIndex = (uint)itemCount;
        entrySegs[itemIndex * 2] = *(uint16_t near *)((int)&GStatsLabels[0].seg + (uint)statIndex * 4);
        *(uint16_t *)(&menuItems + itemIndex * 4) = labelOfs;
        itemCount = itemCount + 1;
      }
    }
    entries_00.seg = _SS;
    entries_00.ofs = (uint16_t)&menuItems;
    inputResult = uiInputText(entries_00,(uint)itemCount,far_from_u32((uint32_t)(0x0)),0x0,0);
    inputCode = (char)inputResult;
    if (inputCode == '\0') {
      return 0;
    }
    if (inputCode != '\x01') {
      ((char_sheet_t *)sheet)->stats[statChoices[0]] =
           ((char_sheet_t *)sheet)->stats[statChoices[0]] + 1;
      ((char_sheet_t *)sheet)->stats[statChoices[((uint)inputResult & 0xff) - 1]] =
           ((char_sheet_t *)sheet)->stats[statChoices[((uint)inputResult & 0xff) - 1]] - 2;
      manage_openTalkWindow();
      manage_drawStatPanel(sheet);
    }
  }
  return 1;
}


/* 4d05:1095 */

uint16_t __cdecl16far alignmentDlg(char_sheet_t *sheet)

{
  byte *maskPtr;            /* &sheet->statMask, the flag byte set */
  uint16_t widths;
  far_t dst;
  char *inputResult;
  uint choice;
  far_t entries;
  char align;
  uint8_t inputBuf;
  
  (*(uint8_t *)((uint8_t *)&(dst.seg))) = (char)_SS;
  dst.ofs = (uint16_t)&inputBuf;
  (*(uint8_t *)((uint8_t *)&(dst.seg) + 1)) = (char)(_SS >> 8);
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x24104a03))).ofs, (8));
  do {
    drawString((char *)"Select an alignment.",0x2410,0x10);
    inputResult = uiInputText(far_from_u32((uint32_t)(0x24104927)),3,far_from_u32((uint32_t)(0x0)),0x0,0);
    choice = (uint)inputResult & 0xff;
    if (choice == 0) {
      return 0;
    }
    align = (char)inputResult;
    ((char_sheet_t *)sheet)->alignment = align - 1;
    maskPtr = &((char_sheet_t *)sheet)->statMask;
    *maskPtr = *maskPtr | 4;
    if (CurPartySlot != '\0') {
      return 1;
    }
    widths = *(uint16_t near *)((int)&GAlignmentString.seg + choice * 4);
    drawString((char *)((far_t *)&GAlignmentString + choice)->ofs,widths,(char)widths);
    entries.seg = _SS;
    entries.ofs = (uint16_t)&inputBuf;
    inputResult = uiInputText(entries,2,far_from_u32((uint32_t)(0x0)),0x0,0);
    if (((uint)inputResult & 0xff) == 0) {
      return 0;
    }
  } while (((uint)inputResult & 0xff) != 1);
  return 1;
}



/* 4d05:1146 */

bool __cdecl16far uiPickGender(char_sheet_t *sheet)

{
  char *inputStr;           /* ovr_uiInputText's result */
  bool gotInput;            /* whether the input was non-empty */
  char gender;
  
  drawString((char *)(char *)(dgroupStrings_4FB1 + 0x0),0x2410,0);
  inputStr = uiInputText(far_from_u32((uint32_t)(0x24104933)),2,far_from_u32((uint32_t)(0x0)),0x0,0);
  gotInput = ((uint)inputStr & 0xff) != 0;
  if (gotInput) {
    gender = (char)inputStr;
    ((char_sheet_t *)sheet)->gender = gender - 1;
  }
  return gotInput;
}



/* 4d05:118b */

/* Returns the AD&D ability modifier for a score (-3..+3 at the 4/6/9/13/16/18 thresholds). */

undefined1 __cdecl16far manage_abilityModifier(byte abilityScore)

{
  undefined1 modifier;
  
  if (abilityScore < 4) {
    modifier = 0xfd;
  }
  else if (abilityScore < 6) {
    modifier = 0xfe;
  }
  else if (abilityScore < 9) {
    modifier = 0xff;
  }
  else if (abilityScore < 0xd) {
    modifier = 0;
  }
  else if (abilityScore < 0x10) {
    modifier = 1;
  }
  else if (abilityScore < 0x12) {
    modifier = 2;
  }
  else {
    modifier = 3;
  }
  return modifier;
}



/* 4d05:11cb */

/* Rolls and stores the party member's hit points, then sets statMask bit 4. */

void __cdecl16far manage_rollHitPoints(char_sheet_t *sheet)

{
  /* Re-derived: one hit die per race, rolled below the class limit, plus the constitution
     modifier and one, floored at 1; the total goes into both hp bytes and the 0x10 stat
     mask bit is set. */
  char conBonus;
  uint16_t roll;
  uint rollLo;
  int addend;
  char_sheet_t *sh;
  int i;
  far_t dst;
  uint8_t classLimits;
  int total;

  dst.seg = _SS;
  dst.ofs = (uint16_t)&classLimits;
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x24104a0b))).ofs, (7));
  total = 0;
  for (i = 0; sh = (char_sheet_t *)sheet, i < (int)(uint)sh->race; i = i + 1) {
    roll = randBelow((uint)(&classLimits)[sh->cls],0);
    rollLo = roll & 0xff;
    conBonus = manage_abilityModifier(sh->stats[4]);
    addend = rollLo + (int)conBonus + 1;
    if (addend < 1) {
      addend = 1;
    }
    total = total + addend;
  }
  sh->hp[0] = (byte)total;
  sh->hp[1] = (byte)total;
  sh->statMask = sh->statMask | 0x10;
  return;
}



/* 4d05:125c */

/* Class code -> the character's animation/sprite index: classes 0..3 keep their own index,
   4/5/6 map to 0xa/8/0xb, anything else to 0.  Re-derived from the image (seven-entry jump
   table at CS:0x1288); the former body was another screen's text code. */

byte __cdecl16far chargen_switch(uint16_t index)

{
  switch (index & 0xff) {
  case 0:
  case 1:
  case 2:
  case 3:
    return (byte)index;
  case 4:
    return 0xa;
  case 5:
    return 8;
  case 6:
    return 0xb;
  default:
    return 0;
  }
}


/* 4d05:1296 */

char_sheet_t * __cdecl16far chargen(void)

{
  undefined1 stk_ff61;   /* stack slot ff61 */
  uint16_t descWord;
  far_t entries;
  far_t entries_00;
  far_t dst;
  far_t handle;
  far_t handle_00;
  bool genderPicked;
  char *textInput;
  char *switchVal;
  char *statusText;
  int entryPos;
  int nameOfs;
  uint dlgResult;
  uint dxSeg;             /* the segment the image holds in DX at entry */
  uint16_t widths;
  int entryIdx;
  char itemHotkeys [11];
  uint8_t menuItems;
  uint16_t itemSegs [21];
  static char msg[64];   /* DGROUP-backed formatting buffer */
  char_sheet_t *sheet;
  uint sheetSeg;
  int statIdx;
  uint choice;
  char *inputText;
  uint16_t widSeg;
  uint8_t keepDiscard;
  
  (*(uint8_t *)((uint8_t *)&(dst.seg))) = (char)_SS;
  dst.ofs = (uint16_t)&keepDiscard;
  (*(uint8_t *)((uint8_t *)&(dst.seg) + 1)) = (char)((uint)_SS >> 8);
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x24104a16))).ofs, (8));
  fmFreeAudio(1);
  ovc13_redrawPanelCells();
  sheet = stshAlloc(0xae);
  sheetSeg = dxSeg;
  do {
    while( true ) {
      _fmemset(MK_FP(sheetSeg, (uint16_t)sheet), 0, 0xae);
      sheet->charIndex = 0xff;
      while( true ) {
        if (TimerSeed.lo == 0 && TimerSeed.hi == 0) {
          TimerSeed.hi = *(uint16_t far *)((uint8_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs) +  2);
          TimerSeed.lo = *(uint16_t far *)MK_FP(BDA_DailyTimeCounter.seg, BDA_DailyTimeCounter.ofs);
        }
        srand8(CONCAT13((char)(TimerSeed.hi >> 8),CONCAT12((char)TimerSeed.hi,TimerSeed.lo)));
        manage_openTalkWindow();
        manage_rollStats(sheet,(char)sheetSeg);
        manage_drawStatPanel((char_sheet_t far *)
                           CONCAT13((char)(sheetSeg >> 8),CONCAT12((char)sheetSeg,sheet)));
        itemSegs[0] = 0x2410;
        menuItems = 0x4fce;
        itemHotkeys[0] = '\0';
        itemSegs[2] = 0;
        itemSegs[1] = 0;
        entryPos = 1;
        for (statIdx = 0; entryIdx = entryPos + 1, statIdx < 4; statIdx = statIdx + 1) {
          itemHotkeys[entryPos] = (char)statIdx + '\x02';
          descWord = *(uint16_t *)(&GUnitDescriptions[statIdx]);
          itemSegs[entryIdx * 2] = *(uint16_t *)((uint8_t *)&GUnitDescriptions[statIdx] + 2);
          *(uint16_t *)(&menuItems + entryIdx * 4) = descWord;
          entryPos = entryIdx;
        }
        itemHotkeys[entryPos] = '\x06';
        if (sheet->stats[4] < 9) {
          itemSegs[entryIdx * 2] = 0;
          (&menuItems + entryIdx * 4)[0] = 0x0;
          (&menuItems + entryIdx * 4)[1] = 0x0;
        }
        else {
          itemSegs[entryIdx * 2] = GUnitDescriptions[4].seg;
          *(uint16_t *)(&menuItems + entryIdx * 4) = GUnitDescriptions[4].ofs;
        }
        entryIdx = entryPos + 2;
        itemHotkeys[entryPos + 1] = '\a';
        if (sheet->stats[1] < 9) {
          itemSegs[entryIdx * 2] = 0;
          (&menuItems + entryIdx * 4)[0] = 0x0;
          (&menuItems + entryIdx * 4)[1] = 0x0;
        }
        else {
          itemSegs[entryIdx * 2] = GUnitDescriptions[5].seg;
          *(uint16_t *)(&menuItems + entryIdx * 4) = GUnitDescriptions[5].ofs;
        }
        entryIdx = entryPos + 3;
        itemHotkeys[entryPos + 2] = '\b';
        if ((sheet->stats[4] < 9) || (sheet->stats[3] < 9)) {
          itemSegs[entryIdx * 2] = 0;
          (&menuItems + entryIdx * 4)[0] = 0x0;
          (&menuItems + entryIdx * 4)[1] = 0x0;
        }
        else {
          itemSegs[entryIdx * 2] = GUnitDescriptions[6].seg;
          *(uint16_t *)(&menuItems + entryIdx * 4) = GUnitDescriptions[6].ofs;
        }
        drawString((char *)"Reroll ability scores, or select the character\'s class.",0x2410,
                       0x10);
        entries.seg = (uint16_t)_SS;
        entries.ofs = (uint16_t)&menuItems;
        textInput = uiInputText(entries,9,far_from_u32((uint32_t)(0x0)),0x0,0);
        choice = (uint)textInput & 0xff;
        if (choice != 0) {
          choice = (uint)(char)(&stk_ff61)[choice];
        }
        if (choice == 0) goto L_chargen_17B2;
        if (choice != 1) break;
        TimerSeed.hi = 0;
        TimerSeed.lo = 0;
      }
      choice = choice - 1;
      if (Difficulty < 2) {
        sheet->flags5d = sheet->flags5d | 4;
      }
      else {
        sheet->flags5d = sheet->flags5d | 6;
      }
      sheet->cls = (char)choice - 1;
      switchVal = chargen_switch(CONCAT11(0x24,sheet->cls));
      sheet->classStr = (byte)switchVal;
      sheet->race = 6;
      nameOfs = (uint)sheet->cls * 0x94 + (uint)sheet->race * 4;
      widths = *(uint16_t *)(nameOfs + -4);
      (sheet->name).seg = *(uint16_t *)(nameOfs + -2);
      (&sheet->name)->ofs = widths;
      sheet->statMask = sheet->statMask | 8;
      sheet->statMask = sheet->statMask | 1;
      if (Difficulty == 1) {
        *(uint16_t *)((int)&sheet->gold + 2) = 0;
        *(uint16_t *)&sheet->gold = 500;
      }
      else if (Difficulty == 2) {
        *(uint16_t *)((int)&sheet->gold + 2) = 0;
        *(uint16_t *)&sheet->gold = 300;
      }
      else {
        *(uint16_t *)((int)&sheet->gold + 2) = 0;
        *(uint16_t *)&sheet->gold = 100;
      }
      sheet->buildType[0] = 7;
      sheet->partySlot = 0xff;
      manage_drawStatPanel((char_sheet_t far *)
                         CONCAT13((char)(sheetSeg >> 8),CONCAT12((char)sheetSeg,sheet)));
      dlgResult = abilitiesDlg((char_sheet_t *)
                           CONCAT13((char)(sheetSeg >> 8),CONCAT12((char)sheetSeg,sheet)));
      if ((dlgResult & 0xff) == 0) break;
      manage_rollHitPoints
                ((char_sheet_t *)
                 CONCAT13((char)(sheetSeg >> 8),CONCAT12((char)sheetSeg,sheet)));
      while( true ) {
        manage_drawStatPanel((char_sheet_t far *)
                           CONCAT13((char)(sheetSeg >> 8),CONCAT12((char)sheetSeg,sheet)));
        dlgResult = alignmentDlg((char_sheet_t *)
                             CONCAT13((char)(sheetSeg >> 8),CONCAT12((char)sheetSeg,sheet)));
        if ((dlgResult & 0xff) == 0) break;
L_chargen_1661:
        manage_openTalkWindow();
        manage_drawStatPanel((char_sheet_t far *)
                           CONCAT13((char)(sheetSeg >> 8),CONCAT12((char)sheetSeg,sheet)));
        genderPicked = uiPickGender((char_sheet_t *)
                             CONCAT13((char)(sheetSeg >> 8),CONCAT12((char)sheetSeg,sheet)));
        if (genderPicked) {
          do {
            manage_blitTalkWindow();
            drawString((char *)"Select the character\'s name.",0x2410,0x10);
            while (inputText = uiReadString((char *)0x0,0,6,(char *)0x0,0,0), widSeg = widths,
                  inputText == (char *)0x0 && widths == 0) {
              if (inputCancelled != '\0') {
                if (UserWantsExit == '\0') goto L_chargen_1661;
                goto L_chargen_17B2;
              }
              manage_blitTalkWindow();
              drawString((char *)"Please type your character\'s name. Esc go back.",0x2410,0x10)
              ;
            }
            drawString((char *)0x28c75,0x2410,0x10);
            strncpy((char *)((char *)CONCAT22(sheetSeg,sheet)), (char *)((char *)CONCAT22(widSeg,inputText)), (0x27));
            (*(uint8_t *)((uint8_t *)&(handle.seg))) = (char)widSeg;
            handle.ofs = (uint16_t)inputText;
            (*(uint8_t *)((uint8_t *)&(handle.seg) + 1)) = (char)(widSeg >> 8);
            stshFree(handle);
            statusText = stsprintf(msg,(char *)CONCAT22(0x505a,_SS),
                                   (char *)CONCAT22(sheet,(char *)0x26510),
                                   (char)sheetSeg);
            drawString(statusText,widths,(char)widths);
            entries_00.seg = (uint16_t)_SS;
            entries_00.ofs = (uint16_t)&keepDiscard;
            textInput = uiInputText(entries_00,2,far_from_u32((uint32_t)(0x0)),0x0,0);
            choice = (uint)textInput & 0xff;
            if (choice != 0) {
              if (choice != 2) {
                sheet->statMask = sheet->statMask | 2;
                manage_openTalkWindow();
                manage_drawStatPanel((char_sheet_t far *)
                                   CONCAT13((char)(sheetSeg >> 8),
                                            CONCAT12((char)sheetSeg,sheet)));
                TimerSeed.lo = 0;
                TimerSeed.hi = 0;
                return sheet;
              }
              break;
            }
          } while (UserWantsExit == '\0');
          goto L_chargen_17B2;
        }
        if (UserWantsExit != '\0') goto L_chargen_17B2;
      }
      if (UserWantsExit != '\0') goto L_chargen_17B2;
    }
  } while (UserWantsExit == '\0');
L_chargen_17B2:
  (*(uint8_t *)((uint8_t *)&(handle_00.seg))) = (char)sheetSeg;
  handle_00.ofs = (uint16_t)sheet;
  (*(uint8_t *)((uint8_t *)&(handle_00.seg) + 1)) = (char)(sheetSeg >> 8);
  stshFree(handle_00);
  return (char_sheet_t *)0x0;
}



/* 4d05:17c7 */

/* Stops music/agents and opens the settlement screen for a party slot (manage_settlementScreen),
   restoring the menu afterwards. */

void __cdecl16far manage_showSettlementScreen(uint8_t partySlot)

{
  attact_refreshAgentState();
  draw_freeRingBuffers();
  stop_audio();
  CurMusicType = 0xff;
  savedMenuItem = GMenuItem;
  MenuModeSaved = MenuMode;
  TextBlitDstSeg = 0xa000;
  manage_settlementScreen(partySlot);
  if (Cancelled == '\0') {
    stats_openCastlePanel();
    ovc41_closeMenu();
  }
  return;
}



/* 4d05:1835 */
void __cdecl16far manage_textHalflingCastle(void)

{
  far_t gfx;
  far_t dst;
  far_t handle;
  char *sayText;
  char *inputText;
  char_sheet_t *widths;
  far_t entries;
  char_sheet_t *newLeader;
  int sheetSeg;
  uint8_t inputBuf;
  uint inputResult;
  int leaderIdx;
  
  (*(uint8_t *)((uint8_t *)&(dst.seg))) = (char)_SS;
  dst.ofs = (uint16_t)&inputBuf;
  (*(uint8_t *)((uint8_t *)&(dst.seg) + 1)) = (char)(_SS >> 8);
  memcpy((char *)(dst).ofs, (char *)(far_from_u32((uint32_t)(0x24104a1e))).ofs, (8));
  gfx.seg = FontHandle.seg;
  gfx.ofs = FontHandle.ofs;
  blitLoadRleGfx(gfx,far_from_u32((uint32_t)(0xa000c31d)),0);
  attact_refreshAgentState();
  draw_freeRingBuffers();
  stop_audio();
  CurMusicType = 0xff;
  savedMenuItem = GMenuItem;
  MenuModeSaved = MenuMode;
  TextBlitDstSeg = 0xa000;
  for (leaderIdx = 0; sheetSeg = 0x2410, leaderIdx < (int)(uint)GLeaderCount; leaderIdx = leaderIdx + 1
      ) {
    if ((((GLeaderSheets[leaderIdx])->active != '\0') &&
        ((GLeaderSheets[leaderIdx])->x == GfxRndSeed)) &&
       ((GLeaderSheets[leaderIdx])->y == GfxRndSeed2)) {
      if (GCharLevelsInc != '\0') {
        GLeaderSheets[leaderIdx]->gold = GLeaderSheets[leaderIdx]->gold + 10000;
        GCharLevelsInc = '\0';
      }
      manage_settlementScreen((byte)leaderIdx);
      stats_openCastlePanel();
      ovc41_closeMenu();
      return;
    }
  }
  stats_drawStatsPanel();
  if (PartyCount == 0) {
    if (PartySize <= CurPartySlot) {
      ovc41_closeMenu();
      return;
    }
    newLeader = chargen();
    if (newLeader == (char_sheet_t *)0x0 && sheetSeg == 0) {
      stats_openCastlePanel();
      ovc41_closeMenu();
      return;
    }
    leaderIdx = 0;
    while ((leaderIdx < (int)(uint)GLeaderCount &&
           ((GLeaderSheets[leaderIdx])->statMask != '\0'))) {
      leaderIdx = leaderIdx + 1;
    }
    if (leaderIdx < (int)(uint)GLeaderCount) {
      PartyCount = (byte)leaderIdx + 1;
      handle.ofs = far_ofs_u32(GLeaderSheets[PartyCount - 1]);
      handle.seg = (uint16_t)SEG_OF(GLeaderSheets[PartyCount - 1]);
      stshFree(handle);
    }
    else {
      if (0x4f < GLeaderCount) {
                    /* WARNING: Subroutine does not return */
        stExit(0x1d);
      }
      PartyCount = GLeaderCount + 1;
      GLeaderCount = PartyCount;
    }
    newLeader->statMask = newLeader->statMask | 0x40;
    newLeader->charIndex = PartyCount - 1;
    widths = (char_sheet_t *)((char *)0x2627a);
    GLeaderSheets[PartyCount - 1] =
        (char_sheet_t far *)MK_FP((uint16_t)sheetSeg, (uint16_t)newLeader);
    if (CurPartySlot == 0) {
      newLeader->titleIndex = 1;
    }
    CurPartySlot = CurPartySlot + 1;
  }
  else {
    manage_openTalkWindow();
    sheetSeg = (int)SEG_OF(GLeaderSheets[PartyCount - 1]);
    newLeader = (char_sheet_t *)far_ofs_u32(GLeaderSheets[PartyCount - 1]);
    widths = newLeader;
    manage_drawStatPanel((char_sheet_t far *)
                       CONCAT13((char)((uint)sheetSeg >> 8),CONCAT12((char)sheetSeg,newLeader)));
  }
  sayText = fmVsprintf((char *)(dgroupStrings_5063 + 0xF),
                          (char *)CONCAT13((char)((uint)sheetSeg >> 8),
                                           CONCAT12((char)sheetSeg,newLeader)));
  drawString(sayText,(uint16_t)widths,(char)widths);
  entries.seg = _SS;
  entries.ofs = (uint16_t)&inputBuf;
  inputText = uiInputText(entries,2,far_from_u32((uint32_t)(0x0)),0x0,0);
  inputResult = (uint)inputText & 0xff;
  if (inputResult == 1) {
    leaderIdx = PartyCount - 1;
    if (CurPartySlot == 1) {
      ovc18_checkFortressPlacement('\x02');
    }
    else {
      ovc18_checkFortressPlacement('\x01');
    }
    ovc41_closeMenu();
  }
  else {
    stats_openCastlePanel();
    ovc41_closeMenu();
  }
  return;
}


/* 4d05:1b1d */

/* Returns the index of the first leader with a non-zero level, or 0xff. */

byte __cdecl16far manage_findFirstLeader(void)

{
  byte leaderIdx;           /* 0 .. GLeaderCount, the leader with a title */
  
  leaderIdx = 0;
  while( true ) {
    if (GLeaderCount <= leaderIdx) {
      return 0xff;
    }
    if ((GLeaderSheets[leaderIdx])->titleIndex != '\0') break;
    leaderIdx = leaderIdx + 1;
  }
  return leaderIdx;
}



/* 4d05:1b51 */

/* [R6] touches GLeaderCount */

byte __cdecl16far manage_findNextLeaderFor(byte partyIndex)

{
  /* Re-derived from 4d05:1b51: scan leader indices from partyIndex, wrapping at
     GLeaderCount, skipping the first leader and partyIndex itself, and return the first
     leader whose sheet byte +0x3d is set and whose +0x3f byte equals the party's own.
     0xff means none.  The original writes only AL (mov al,[bp-2] at 0x40A1A, mov al,0xff
     at 0x40A3A), so the exported CONCAT11 high bytes were stale-AH noise. */
  byte firstLeader;
  byte leaderIdx;
  uint32_t sheetRef;

  firstLeader = manage_findFirstLeader();
  leaderIdx = partyIndex;
  do {
    if ((((leaderIdx < GLeaderCount) && (leaderIdx != firstLeader)) &&
        (leaderIdx != partyIndex)) &&
       (*((char far *)GLeaderSheets[leaderIdx] + 0x3d) != '\0')) {
      sheetRef = (uint32_t)GLeaderSheets[leaderIdx];
      if (*(char *)((int)sheetRef + 0x3f) ==
          *((char far *)GLeaderSheets[partyIndex] + 0x3f)) {
        return leaderIdx;
      }
    }
    leaderIdx = leaderIdx + 1;
    if (GLeaderCount <= leaderIdx) {
      leaderIdx = 0;
    }
  } while (leaderIdx != partyIndex);
  return 0xff;
}



/* 4d05:1bee */

/* Settlement screen: a redraw loop that rebuilds the menu for the current leader and dispatches the
   chosen entry.  500 instructions, 14 overlay + 10 near calls (C 24, image 24).

   Overlay pairs are named from this module's own derived code and checked against their pushed-word
   counts at every site: 0x150,0x34 = ovr_stshAlloc, 0x1f0,0x34 = ovr_ovc41_closeMenu,
   0x210,0x39 = ovr_season_getDifficulty, 0x1c8,0x20 = ovr_uiInputText, 0x170,0x7a = ovr_stsprintf,
   0x160,0x2a = ovr_ovc15_capitalize, 0x140,0x2a = ovr_stop_audio.  `0x278,0x20` (Help) has no entry
   in audit/overlay_segments.csv and no same-module vote, so it stays a documented gap.

   `items[]` holds the menu far pointers and `codes[]` the per-item code at the same index; the codes
   are dispatched through the nine-entry jump table at cs:0x2168 (codes 2..0xa). */
void __cdecl16far manage_settlementScreen(byte partyIndex)

{
  char_sheet_t far *sheet;
  far_t items[9];
  byte codes[13];
  char title[0x190];
  char nameBuf[0x54];
  uint16_t popularity;
  byte found;
  byte firstPass;
  byte titleKept;
  byte redraw;
  byte sel;
  byte n;

  stshAlloc();
  popularity = manage_meanPopularity();
  ovc41_closeMenu();
  Seed_2000_d1da = GfxRndSeed;
  Seed_2000_d1d8 = GfxRndSeed2;
  firstPass = 0;
  Cancelled = 0;
  titleKept = 0;

  do {
    manage_openTalkWindow();
    sheet = GLeaderSheets[partyIndex];
    if (sheet->faction == 0) {
      GfxRndSeed = sheet->x;
      GfxRndSeed2 = sheet->y;
    }
    else {
      GfxRndSeed = Seed_2000_d1da;
      GfxRndSeed2 = Seed_2000_d1d8;
    }
    partyFilter = partyIndex;
    unitTypeFilter = 0xfe;
    stshAlloc();
    unitTypeFilter = 0xff;
    partyFilter = 0xff;
    manage_drawStatPanel(sheet);
    found = manage_findFirstLeader();

    if (titleKept == 0) {
      if (found == partyIndex) {
        if (GHighScoreSaved == 0) {
          stsprintf((char far *)MK_FP(_SS,title),(char far *)MK_FP(_DS,(char *)(dgroupStrings_5063 + 0x1E)),
                        (uint16_t)(GYear + 1),RankReqMsgPtrs[sheet->alignment]);
        }
        else {
          stsprintf((char far *)MK_FP(_SS,title),
                        (char far *)MK_FP(_DS,(char *)(dgroupStrings_5063 + 0x2A)),
                        (uint16_t)(GYear + 1),
                        (char far *)MK_FP(menuHighlightTable[sheet->alignment].seg,
                                          menuHighlightTable[sheet->alignment].ofs));
        }
      }
      else {
        title[0] = 0;
      }
    }

    n = 0;
    /* the other leader seen by findFirstLeader: its title far pointer, read from the table based at
       GStatsLabels[4] (0x4955 in the original DGROUP, the same base manage_playerTitle uses). */
    if ((sheet->faction == 0) && (found != 0xff) && (found != partyIndex)) {
      items[n] = (GStatsLabels + 4)[GLeaderSheets[found]->titleIndex * 2 +
                                    GLeaderSheets[found]->gender];
    }
    else {
      items[n].seg = 0;
      items[n].ofs = 0;
    }
    codes[n] = 2;
    n++;

    if ((sheet->faction == 0) && (manage_findNextLeaderFor(partyIndex) != 0xff)) {
      items[n].seg = (uint16_t)_DS;
      items[n].ofs = (uint16_t)(char *)(dgroupStrings_5063 + 0x42);
    }
    else {
      items[n].seg = 0;
      items[n].ofs = 0;
    }
    codes[n] = 3;
    n++;

    if (sheet->faction == 0) {
      if ((sheet->flags5d & 2) == 0) {
        items[n].seg = (uint16_t)_DS;
        items[n].ofs = (uint16_t)"Auto-build    \x7f";
      }
      else {
        items[n].seg = (uint16_t)_DS;
        items[n].ofs = (uint16_t)(char *)(dgroupStrings_5063 + 0x5E);
      }
    }
    else {
      items[n].seg = 0;
      items[n].ofs = 0;
    }
    codes[n] = 8;
    n++;

    items[n].seg = (uint16_t)_DS;
    items[n].ofs = (uint16_t)"Census";
    codes[n] = 4;
    n++;

    items[n].seg = (uint16_t)_DS;
    items[n].ofs = (uint16_t)(char *)(dgroupStrings_5063 + 0x70);
    codes[n] = 5;
    n++;

    if ((sheet->faction == 0) && (found == partyIndex)) {
      items[n].seg = (uint16_t)_DS;
      items[n].ofs = (uint16_t)(char *)(dgroupStrings_5063 + 0x79);
      codes[n] = 6;
      n++;
      items[n].seg = (uint16_t)_DS;
      items[n].ofs = (uint16_t)(char *)(dgroupStrings_5063 + 0x86);
      codes[n] = 7;
      n++;
    }

    items[n].seg = (uint16_t)_DS;
    items[n].ofs = (uint16_t)"Help";
    codes[n] = 0xa;
    n++;

    items[n].seg = (uint16_t)_DS;
    items[n].ofs = (uint16_t)"Done";
    codes[n] = 1;
    n++;

    /* one-shot sound selection on the first draw */
    if ((sheet->faction == 0) && (firstPass == 0)) {
      if ((uint8_t)season_getDifficulty() <= popularity) {
        SfxPending = 0x41;
      }
      else if (popularity <= 0x1e) {
        SfxPending = 0x5b;
      }
      else {
        SfxPending = 0x3c;
      }
      CurSfxType3 = 0x3c;
      firstPass = 1;
    }

    sel = uiInputText(items,n,(char far *)MK_FP(_SS,title),0);
    if (sel != 0) {
      sel = codes[sel - 1];
    }
    redraw = 0;
    titleKept = 0;
    switch (sel - 2) {
    case 0:
      partyIndex = found;
      redraw = 1;
      break;
    case 1:
      partyIndex = manage_findNextLeaderFor(partyIndex);
      redraw = 1;
      break;
    case 2:
      manage_textTotalPopulation(partyIndex);
      if (Cancelled == 0) {
        redraw = 1;
      }
      break;
    case 3:
      manage_textAllProperty(partyIndex);
      if (Cancelled == 0) {
        redraw = 1;
      }
      break;
    case 4:
      manage_textTotalPopulation(0xff);
      if (Cancelled == 0) {
        redraw = 1;
      }
      break;
    case 5:
      manage_textAllProperty(0xff);
      if (Cancelled == 0) {
        redraw = 1;
      }
      break;
    case 6:
      sheet->flags5d = (byte)(sheet->flags5d ^ 2);
      if ((sheet->flags5d & 2) == 0) {
        stsprintf((char far *)MK_FP(_SS,title),
                      (char far *)MK_FP(_DS,(char *)(dgroupStrings_5063 + 0x9D)),
                      ovc15_capitalize((char far *)MK_FP(_SS,nameBuf),sheet));
      }
      else {
        stsprintf((char far *)MK_FP(_SS,title),
                      (char far *)MK_FP(_DS,(char *)(dgroupStrings_5063 + 0xC4)),
                      ovc15_capitalize((char far *)MK_FP(_SS,nameBuf),sheet));
      }
      titleKept = 1;
      redraw = 1;
      break;
    case 7:
      /* code 9: the jump table's seventh entry is the loop tail itself, i.e. no action */
      break;
    case 8:
      /* GAP: `lcall 0x278,0x20` - the selector has no entry in audit/overlay_segments.csv and no
         same-module vote names it, so no call can be emitted. */
      redraw = 1;
      break;
    }
  } while (redraw != 0);

  if (Cancelled == 0) {
    GfxRndSeed = Seed_2000_d1da;
    GfxRndSeed2 = Seed_2000_d1d8;
    stshAlloc();
    stop_audio();
  }
}

/* 4d05:217a */

/* Long itoa in base 10 */

char far * __cdecl16far litoa10(char far *buf,long n)

{
  bool negative;            /* set when the value was negated */
  size_t textLen;
  uint16_t len;
  bool borrow;              /* the borrow out of the low word's negation */
  uint32_t digit;
  long dividend;
  long lVar4;
  int valueArg;            /* the caller's value, negated when negative */
  
  if ((valueArg < 1) && (valueArg < 0)) {
    negative = true;
    borrow = (*(uint16_t *)((uint8_t *)&(n) + 2)) != 0;
    (*(uint16_t *)((uint8_t *)&(n) + 2)) = -(*(uint16_t *)((uint8_t *)&(n) + 2));
    valueArg = -(uint)borrow - valueArg;
  }
  else {
    negative = false;
  }
  dividend = CONCAT22(valueArg,(*(uint16_t *)((uint8_t *)&(n) + 2)));
  digit = ((long)(dividend) % (long)(10));
  *(char *)CONCAT22((uint16_t)n,buf) = (char)digit + '0';
  buf[1] = '\0';
  while (lVar4 = ((long)(dividend) / (long)(10)), lVar4 != 0) {
    textLen = strlen((char *)CONCAT22((uint16_t)n,buf));
    if ((textLen & 3) == 3) {
      textLen = strlen((char *)CONCAT22((uint16_t)n,buf));
      _fmemmove((char far *)MK_FP((uint16_t)n,buf + 1),(char far *)MK_FP((uint16_t)n,buf),len + 1)
      ;
      *(char *)CONCAT22((uint16_t)n,buf) = ',';
    }
    textLen = strlen((char *)CONCAT22((uint16_t)n,buf));
    _fmemmove((char far *)MK_FP((uint16_t)n,buf + 1),(char far *)MK_FP((uint16_t)n,buf),len + 1)
    ;
    dividend = ((long)(dividend) / (long)(10));
    lVar4 = ((long)(dividend) % (long)(10));
    *(char *)CONCAT22((uint16_t)n,buf) = (char)lVar4 + '0';
  }
  if (negative) {
    textLen = strlen((char *)CONCAT22((uint16_t)n,buf));
    _fmemmove((char far *)MK_FP((uint16_t)n,buf + 1),(char far *)MK_FP((uint16_t)n,buf),len + 1)
    ;
    *(char *)CONCAT22((uint16_t)n,buf) = '-';
  }
  return buf;
}



/* 4d05:22b3 */

/* [R1] forwards to manage_4d05_22cf */

void __cdecl16far manage_4d05_22cf_entry(byte charIndex,uint16_t minLevel,uint16_t maxLevel,
                                          uint16_t far *units,uint16_t far *population)

{
  (void)charIndex;
  (void)minLevel;
  (void)maxLevel;
  *units = 0;
  *population = 0;
  if (EntityCount != 0) {
    manage_countEntitiesInRange();
  }
  return;
}



/* 4d05:22cf */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* WARNING: Unknown calling convention -- yet parameter storage is locked */
/* [R6] touches Entities, GMenuStrings */

void manage_countEntitiesInRange(void)

{
  char clParty;              /* the party index the image carries in CL */
  int bpArg;
  int siArg;
  
  if (clParty != -1) {
    manage_countEntitiesInRange2();
    return;
  }
  if (((AgntGs[(uint)(Entities)[siArg].base.gindex].ai == '\0') &&
      (*(byte *)(bpArg + 8) <= (Entities)[siArg].base.level)) &&
     ((Entities)[siArg].base.level <= *(byte *)(bpArg + 10))) {
    *(int *)*(uint32_t *)(bpArg + 0xc) = *(int *)*(uint32_t *)(bpArg + 0xc) + 1;
    *(int *)*(uint32_t *)(bpArg + 0x10) =
         *(int *)*(uint32_t *)(bpArg + 0x10) +
         (uint)(Entities)[siArg].base.animFrame;
  }
  if (EntityCount <= siArg + 1U) {
    return;
  }
  manage_countEntitiesInRange();
  return;
}



/* 4d05:2371 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* [R6] touches Entities, animFrame */

void __cdecl16far manage_countEntitiesInRange2(void)

{
  char clParty;              /* the party index the image carries in CL */
  int bpArg;
  int siArg;
  
  if (((AGNT_FIELD(&(Entities)[siArg], base.entity, 3) == clParty) &&
      (*(byte *)(bpArg + 8) <= (Entities)[siArg].base.level)) &&
     ((Entities)[siArg].base.level <= *(byte *)(bpArg + 10))) {
    *(int *)*(uint32_t *)(bpArg + 0xc) = *(int *)*(uint32_t *)(bpArg + 0xc) + 1;
    *(int *)*(uint32_t *)(bpArg + 0x10) =
         *(int *)*(uint32_t *)(bpArg + 0x10) +
         (uint)(Entities)[siArg].base.animFrame;
  }
  if (siArg + 1U < EntityCount) {
    manage_countEntitiesInRange();
    return;
  }
  return;
}



/* 4d05:23c2 */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint16_t __cdecl16far sub_OVC21_manage_c_23C2()

{
  int bpArg;
  int siArg;
  bool cfFlag;               /* the carry the image carries in CF */
  bool zfFlag;               /* the zero flag the image carries in ZF */
  
  if (cfFlag || zfFlag) {
    *(int *)*(uint32_t *)(bpArg + 0xc) = *(int *)*(uint32_t *)(bpArg + 0xc) + 1;
    *(int *)*(uint32_t *)(bpArg + 0x10) =
         *(int *)*(uint32_t *)(bpArg + 0x10) +
         (uint)(Entities)[siArg].base.animFrame;
  }
  if (siArg + 1U < EntityCount) {
    manage_countEntitiesInRange();
    return;
  }
  return;
}



/* 4d05:23fc */

/* [R6] touches GUnitCount, GRecordCount */

int __cdecl16far
manage_structureStat
          (char partyIndex,char unitType,int far *gucA,int far *gucB,int far *gucC
          ,int far *gucD,int far *gucE,int far *gucF,int far *gucG)

{
  byte bldType;            /* GRecords[i].reserved08, a building type */
  int valueB;              /* the second value summed before the subtraction */
  int valueA;              /* the first value summed */
  unit_t *units;           /* a copy of GUnits */
  uint unitIdx;            /* 0xf8..GUnitCount loop index */
  int *outA;                /* the caller's first out-parameter */
  int *outB;                /* the caller's second out-parameter */
  int *outC;                /* the caller's third out-parameter */
  int moveCount;            /* moves that succeeded */
  
  moveCount = 0;
  *gucA = 0;
  *gucB = 0;
  *gucC = 0;
  *gucD = 0;
  *outA = 0;
  *outB = 0;
  *outC = 0;
  unitIdx = 0xf8;
  while( true ) {
    if (GUnitCount <= unitIdx) {
      for (unitIdx = 0; unitIdx < GRecordCount; unitIdx = unitIdx + 1) {
        if ((GRecords[unitIdx].party == partyIndex) &&
           (bldType = GRecords[unitIdx].reserved08, BuildingTypes[bldType].unitType == unitType))
        {
          *gucD = *gucD + 1;
          if (BuildingTypes[bldType].resource == '\x01') {
            *outA = *outA + 1;
          }
          else if (BuildingTypes[bldType].resource == '\x02') {
            *outB = *outB + 1;
          }
          else if (BuildingTypes[bldType].resource == '\x03') {
            *outC = *outC + 1;
          }
        }
      }
      valueA = *outB;
      valueB = *outC;
      *gucA = *gucA - *outB;
      *gucB = *gucB - *outC;
      return moveCount - (valueA + valueB);
    }
    if (partyIndex != -1) break;
    units = GUnits;
    if (((units[unitIdx].unitType != 0xff) &&
        (GLeaderSheets[units[unitIdx].unitType]->faction == '\0')) &&
       (bldType = (units + unitIdx)->bldType, BuildingTypes[bldType].unitType == unitType)) {
      moveCount = moveCount + 1;
      if (BuildingTypes[bldType].resource == '\x01') {
        *gucA = *gucA + 1;
      }
      else if (BuildingTypes[bldType].resource == '\x02') {
        *gucB = *gucB + 1;
      }
      else if (BuildingTypes[bldType].resource == '\x03') {
        *gucC = *gucC + 1;
      }
    }
    unitIdx = unitIdx + 1;
  }
  valueA = manage_findUnitRecord();
  return valueA;
}



/* 4d05:24b1 */

/* WARNING: Instruction at (ram,0x0004f503) overlaps instruction at (ram,0x0004f502)
    */

uint16_t __cdecl16far sub_OVC21_manage_c_24B1()

{
  byte bldTypeVal;
  uint32_t unitPtr;
  uint16_t result;          /* manage_findUnitRecord' result */
  uint16_t unitsSegDead;    /* GUnits' segment, stored and never read */
  uint axVal;             /* the value the image carries in AX */
  uint tallyPtr;
  unit_t *units;            /* a copy of GUnits */
  uint bpArg;
  uint siArg;
  int diArg;
  uint recIdx;              /* 0 .. GRecordCount */
  
  do {
    tallyPtr = axVal;
    *(uint *)(tallyPtr + diArg) = bpArg;
    if (BuildingTypes[(bpArg & 0xff)].unitType == *(char *)(tallyPtr + 8)) {
      *(int *)(tallyPtr - 2) = *(int *)(tallyPtr - 2) + 1;
      if (BuildingTypes[(bpArg & 0xff)].resource == '\x01') {
        *(int *)*(uint32_t *)(tallyPtr + 10) = *(int *)*(uint32_t *)(tallyPtr + 10) + 1;
      }
      else if (BuildingTypes[(bpArg & 0xff)].resource == '\x02') {
        *(int *)*(uint32_t *)(tallyPtr + 0xe) = *(int *)*(uint32_t *)(tallyPtr + 0xe) + 1;
      }
      else if (BuildingTypes[(bpArg & 0xff)].resource == '\x03') {
        *(int *)*(uint32_t *)(tallyPtr + 0x12) = *(int *)*(uint32_t *)(tallyPtr + 0x12) + 1;
      }
    }
    do {
      siArg = siArg + 1;
      if (GUnitCount <= siArg) {
        for (recIdx = 0; recIdx < GRecordCount; recIdx = recIdx + 1) {
          if ((GRecords[recIdx].party == *(char *)(tallyPtr + 6)) &&
             (bldTypeVal = GRecords[recIdx].reserved08,
             BuildingTypes[bldTypeVal].unitType == *(char *)(tallyPtr + 8))) {
            *(int *)*(uint32_t *)(tallyPtr + 0x16) = *(int *)*(uint32_t *)(tallyPtr + 0x16) + 1;
            if (BuildingTypes[bldTypeVal].resource == '\x01') {
              *(int *)*(uint32_t *)(tallyPtr + 0x1a) = *(int *)*(uint32_t *)(tallyPtr + 0x1a) + 1;
            }
            else if (BuildingTypes[bldTypeVal].resource == '\x02') {
              *(int *)*(uint32_t *)(tallyPtr + 0x1e) = *(int *)*(uint32_t *)(tallyPtr + 0x1e) + 1;
            }
            else if (BuildingTypes[bldTypeVal].resource == '\x03') {
              *(int *)*(uint32_t *)(tallyPtr + 0x22) = *(int *)*(uint32_t *)(tallyPtr + 0x22) + 1;
            }
          }
        }
        *(int *)(tallyPtr - 2) =
             *(int *)(tallyPtr - 2) -
             (*(int *)*(uint32_t *)(tallyPtr + 0x1e) + *(int *)*(uint32_t *)(tallyPtr + 0x22));
        *(int *)*(uint32_t *)(tallyPtr + 10) =
             *(int *)*(uint32_t *)(tallyPtr + 10) - *(int *)*(uint32_t *)(tallyPtr + 0x1e);
        *(int *)*(uint32_t *)(tallyPtr + 0xe) =
             *(int *)*(uint32_t *)(tallyPtr + 0xe) - *(int *)*(uint32_t *)(tallyPtr + 0x22);
        return *(uint16_t *)(tallyPtr - 2);
      }
      if (*(char *)(tallyPtr + 6) != -1) {
        result = manage_findUnitRecord();
        return result;
      }
      unitsSegDead = (uint16_t)((ulong)GUnits >> 0x10);
      units = GUnits;
    } while ((units[siArg].unitType == 0xff) ||
            (unitPtr = *(uint32_t *)((uint)units[siArg].unitType << 2),
            *(char *)((int)unitPtr + 0x3f) != '\0'));
    axVal = CONCAT11((char)(siArg * 9 >> 8),(units + siArg)->bldType);
    bpArg = tallyPtr;
  } while( true );
}



/* 4d05:2543 */

/* [R6] touches GUnits, unitType */

uint16_t __cdecl16far manage_findUnitRecord(void)

{
  byte bldType;            /* the unit's building type, fetched repeatedly */
  uint32_t sheetRef;       /* the leader sheet a unit type points at */
  unit_t *units;           /* a copy of GUnits */
  int bpArg;
  uint siArg;
  uint rec;                /* GRecords index */
  uint16_t unitsSeg;       /* segment half of GUnits */
  uint16_t retVal;         /* the value the tail call returns */
  
  unitsSeg = (uint16_t)((ulong)GUnits >> 0x10);
  if (((GUnits)[siArg].unitType == *(byte *)(bpArg + 6)) &&
     (bldType = (GUnits + siArg)->bldType,
     BuildingTypes[bldType].unitType == *(char *)(bpArg + 8))) {
    *(int *)(bpArg + -2) = *(int *)(bpArg + -2) + 1;
    if (BuildingTypes[bldType].resource == '\x01') {
      *(int *)*(uint32_t *)(bpArg + 10) = *(int *)*(uint32_t *)(bpArg + 10) + 1;
    }
    else if (BuildingTypes[bldType].resource == '\x02') {
      *(int *)*(uint32_t *)(bpArg + 0xe) = *(int *)*(uint32_t *)(bpArg + 0xe) + 1;
    }
    else if (BuildingTypes[bldType].resource == '\x03') {
      *(int *)*(uint32_t *)(bpArg + 0x12) = *(int *)*(uint32_t *)(bpArg + 0x12) + 1;
    }
  }
  while( true ) {
    siArg = siArg + 1;
    if (GUnitCount <= siArg) {
      for (rec = 0; rec < GRecordCount; rec = rec + 1) {
        if ((GRecords[rec].party == *(char *)(bpArg + 6)) &&
           (bldType = GRecords[rec].reserved08,
           BuildingTypes[bldType].unitType == *(char *)(bpArg + 8))) {
          *(int *)*(uint32_t *)(bpArg + 0x16) = *(int *)*(uint32_t *)(bpArg + 0x16) + 1;
          if (BuildingTypes[bldType].resource == '\x01') {
            *(int *)*(uint32_t *)(bpArg + 0x1a) = *(int *)*(uint32_t *)(bpArg + 0x1a) + 1;
          }
          else if (BuildingTypes[bldType].resource == '\x02') {
            *(int *)*(uint32_t *)(bpArg + 0x1e) = *(int *)*(uint32_t *)(bpArg + 0x1e) + 1;
          }
          else if (BuildingTypes[bldType].resource == '\x03') {
            *(int *)*(uint32_t *)(bpArg + 0x22) = *(int *)*(uint32_t *)(bpArg + 0x22) + 1;
          }
        }
      }
      *(int *)(bpArg + -2) =
           *(int *)(bpArg + -2) -
           (*(int *)*(uint32_t *)(bpArg + 0x1e) + *(int *)*(uint32_t *)(bpArg + 0x22));
      *(int *)*(uint32_t *)(bpArg + 10) =
           *(int *)*(uint32_t *)(bpArg + 10) - *(int *)*(uint32_t *)(bpArg + 0x1e);
      *(int *)*(uint32_t *)(bpArg + 0xe) =
           *(int *)*(uint32_t *)(bpArg + 0xe) - *(int *)*(uint32_t *)(bpArg + 0x22);
      return *(uint16_t *)(bpArg + -2);
    }
    if (*(char *)(bpArg + 6) != -1) break;
    unitsSeg = (uint16_t)((ulong)GUnits >> 0x10);
    units = GUnits;
    if (((units[siArg].unitType != 0xff) &&
        (sheetRef = *(uint32_t *)((uint)units[siArg].unitType << 2),
        *(char *)((int)sheetRef + 0x3f) == '\0')) &&
       (bldType = (units + siArg)->bldType,
       BuildingTypes[bldType].unitType == *(char *)(bpArg + 8))) {
      *(int *)(bpArg + -2) = *(int *)(bpArg + -2) + 1;
      if (BuildingTypes[bldType].resource == '\x01') {
        *(int *)*(uint32_t *)(bpArg + 10) = *(int *)*(uint32_t *)(bpArg + 10) + 1;
      }
      else if (BuildingTypes[bldType].resource == '\x02') {
        *(int *)*(uint32_t *)(bpArg + 0xe) = *(int *)*(uint32_t *)(bpArg + 0xe) + 1;
      }
      else if (BuildingTypes[bldType].resource == '\x03') {
        *(int *)*(uint32_t *)(bpArg + 0x12) = *(int *)*(uint32_t *)(bpArg + 0x12) + 1;
      }
    }
  }
  retVal = manage_findUnitRecord();
  return retVal;
}



/* 4d05:26f6 */

/* The entry at 0x277a that Ghidra filed separately is the continuation of this function:
   it has no prologue, reuses this frame and is reached by fall-through, so 0x26f6..0x2b08
   is one routine.  (The table's 129-byte size for 0x26f6 stops mid-instruction at 0x2777; the
   `mov byte ptr [bp-0x16],0` at 0x2776 runs to 0x2779.) */
void __cdecl16near manage_textAllProperty(uint16_t partyArg)

{
  long lVar1;
  far_t gfx;
  far_t entries;
  uint16_t *sheetSlot;     /* &GLeaderSheets[partyArg] as a word pair */
  void *pvVar3;
  int statValue;           /* manage_structureStat's result */
  int recOfs;              /* (row + sectBase) * 6 */
  char far *numText;
  uint8_t *sheetPtr;       /* the sheet the slot points at */
  uint16_t inputCode;      /* ovc28_choosePagedEntry's result */
  uint16_t textWidth;      /* 0x50 */
  char apMsg[80];
  char apNum[80];
  uint16_t apNameOfs;
  uint16_t apNameSeg;
  int apUnitTotal;
  int apLvl1Value;
  int apLvl2Value;
  int apLvl3Value;
  int apLvl1Shown;
  int apLvl2Shown;
  int apLvl3Shown;
  uint16_t apUnitCount;
  char far *apNameText;
  int row;                 /* 0..0xc row of the section */
  int sectBase;            /* 0x1a, 0xd or 0 */
  uint16_t fontOfs;
  undefined1 totalLo;      /* low byte of apUnitTotal */
  undefined1 fontSegLo;    /* low byte of Font02.seg */
  undefined1 fontSegHi;
  uint8_t term;
  
  far_t apList[35];
  uint8_t apSel;
  uint8_t apFlag;
  int apI;

  /* The five menu results, then one entry per structure type. */
  for (apI = 0; apI < 5; apI++) {
    apList[apI] = ManageResultPtrs[apI];
  }
  for (apI = 0; apI < 30; apI++) {
    apList[5 + apI] = GStructures[apI].name;
  }
  apSel = 2;
  manage_openTalkWindow();
  apFlag = 0;
L_menuLoop:
  if (((apSel != '\x02') && (apSel != '\x03')) &&
     (apSel != '\x04')) {
  goto L_menuTail;
  }
  if (ScreenMode == '\0') {
    manage_openTalkWindow();
  }
  else {
    gfx.seg = talkwin9Cut1Seg;
    gfx.ofs = talkwin9Cut1Ofs;
  blitGfxRect(gfx,(uint16_t)0,(uint16_t)0,(brect_t far *)MK_FP(0x280,0x44a),0x10,0);
  }
  TextBlitY = 0xc;
  TextBlitX = 0x11;
  if (partyArg == -1) { blitLabel((char far *)(char *)(dgroupStrings_5063 + 0x230),(byte far *)MK_FP(Font02.seg,Font02.ofs),0xde,0x50);
  }
  else {
    sheetSlot = (uint16_t *)((uint)partyArg * 4);
    sheetPtr = (uint8_t *)*sheetSlot;
    apNameSeg = sheetSlot[1];
    apNameOfs =(uint16_t)( sheetPtr);
    textWidth = 0x50;
    term = 0xde;
    fontSegLo = (undefined1)Font02.seg;
    fontSegHi = (undefined1)(Font02.seg >> 8);
    fontOfs = Font02.ofs;
  apNameText = (char far *)ovc45_compute9((char far *)MK_FP(_SS,apNum),(char far *)MK_FP(apNameSeg,apNameOfs),(char far *)MK_FP(Font02.seg,Font02.ofs),0x69,3);
  pvVar3 = manage_playerTitle((char_sheet_t far *)MK_FP(apNameSeg,apNameOfs));
  numText = stsprintf((char far *)MK_FP(_SS,apMsg),(char far *)MK_FP(_DS,0x52a1),(char far *)pvVar3,apNameText);
  blitLabel((char far *)numText,(byte far *)MK_FP(Font02.seg,Font02.ofs),0xde,0x50);
  }
  TextBlitY = TextBlitY + 0xc;
  TextBlitX = 0x11;
  blitLabel((char far *)(char *)(dgroupStrings_5063 + 0x25A),(byte far *)MK_FP(Font02.seg,Font02.ofs),0xde,0xe0);
  manage_drawLabelEndingAt("Total",100,0xe0);
  manage_drawLabelEndingAt("Level 1",0x8c,0xe0);
  manage_drawLabelEndingAt("Level 2",0xb4,0xe0);
  manage_drawLabelEndingAt("Level 3",0xdc,0xe0);
  TextBlitY = TextBlitY + 0xc;
  if (apSel == '\x04') {
    sectBase = 0x1a;
  }
  else if (apSel == '\x03') {
    sectBase = 0xd;
  }
  else {
    sectBase = 0;
  }
  row = 0;
  while( true ) {
    if (0xc < row) break;
    if (row + sectBase < 0x1e) {
      TextBlitX = 0x11;
      recOfs = (row + sectBase) * 6;
  blitLabel((char far *)MK_FP(GStructures[row + sectBase].name.seg,GStructures[row + sectBase].name.ofs),(byte far *)MK_FP(Font02.seg,Font02.ofs),0xde,0xe0);
  statValue = manage_structureStat(partyArg,GStructures[row + sectBase].type,(int far *)&apLvl1Value,(int far *)&apLvl2Value,(int far *)&apUnitTotal,(int far *)&apLvl3Value,(int far *)&apLvl1Shown,(int far *)&apLvl2Shown,(int far *)&apLvl3Shown);
      apUnitCount = (uint16_t)statValue;
      apUnitTotal = statValue;
      if (apLvl3Value == 0) {
        statValue = 100;
        totalLo = (undefined1)apUnitTotal;
  numText = litoa10((char *)&apNum,(long)apUnitTotal);
        manage_blitLabelRight(numText,statValue);
      }
      else {
        statValue = 100;
  numText = stsprintf((char far *)MK_FP(_SS,apMsg),(char far *)MK_FP(_DS,0x52e5),apUnitCount,(uint16_t)apUnitCount);
        manage_blitLabelRight(numText,statValue);
      }
      lVar1 = (long)((row + sectBase) * 6);
      if (*(char near *)((int)&GStructures[0].pad + (int)lVar1) != '\0') {
        if (apLvl1Shown == 0) {
          statValue = 0x8c;
          totalLo = (undefined1)apLvl1Value;
  numText = litoa10((char *)&apNum,(long)apLvl1Value);
          manage_blitLabelRight(numText,statValue);
        }
        else {
          statValue = 0x8c;
  numText = stsprintf((char far *)MK_FP(_SS,apMsg),(char far *)MK_FP(_DS,0x52e5),apUnitCount,(uint16_t)apUnitCount);
          manage_blitLabelRight(numText,statValue);
        }
        if (apLvl2Shown == 0) {
          statValue = 0xb4;
          totalLo = (undefined1)apLvl2Value;
  numText = litoa10((char *)&apNum,(long)apLvl2Value);
          manage_blitLabelRight(numText,statValue);
        }
        else {
          statValue = 0xb4;
  numText = stsprintf((char far *)MK_FP(_SS,apMsg),(char far *)MK_FP(_DS,0x52e5),apUnitCount,(uint16_t)apUnitCount);
          manage_blitLabelRight(numText,statValue);
        }
        if (apLvl3Shown == 0) {
          statValue = 0xdc;
          totalLo = (undefined1)apUnitTotal;
  numText = litoa10((char *)&apNum,(long)apUnitTotal);
          manage_blitLabelRight(numText,statValue);
        }
        else {
          statValue = 0xdc;
  numText = stsprintf((char far *)MK_FP(_SS,apMsg),(char far *)MK_FP(_DS,0x52e5),apUnitCount,(uint16_t)apUnitCount);
          manage_blitLabelRight(numText,statValue);
        }
      }
      TextBlitY = TextBlitY + 0xc;
    }
    row = row + 1;
  }
L_menuTail:
  if (apSel == 0x5) {
    manage_highlightStructures(partyArg,0xfe);
  }
  else {
    manage_highlightStructures(partyArg,
        (uint16_t)*(uint8_t *)((uint16_t)&menuHighlightTable[2].seg + 1 +
                               (uint16_t)apSel * 6));
  }
  keyboardInputMode = 1;
  CurSfxType3 = 0x3c;
  (*(uint8_t *)((uint8_t *)&(entries.seg))) = (char)_SS;
  entries.ofs = (uint16_t)apList;
  (*(uint8_t *)((uint8_t *)&(entries.seg) + 1)) = (char)((uint)_SS >> 8);
  inputCode = ovc28_choosePagedEntry(entries,0x23,(uint16_t)0,0,(uint8_t far *)&apFlag);
  *(undefined1 *)((int)&apSel) = (char)inputCode;
  keyboardInputMode = 0;
  if (((apSel != '\0') && (apSel != '\x01')) &&
     (apSel != -2)) {
  goto L_menuLoop;
  }
  if ((ScreenMode == '\0') && (apSel != -2)) {
    manage_openTalkWindow();
  }
  if (apSel == -2) {
    Cancelled = 1;
  }
  return;
}


/* 4d05:28f4 */

/* [R4] calls litoa10 */

uint16_t __cdecl16far manage_formatNumber(textSeg,owner)
uint16_t textSeg;
int owner;

{
  long lVar1;
  far_t entries;
  int nameOfs;              /* the structure name's offset in GStructures */
  char *numText;           /* litoa10 / ovr_stsprintf's result */
  uint16_t valueSeg;       /* the segment half of the formatted value */
  int bpArg;
  int row;                 /* the 0..0xc row of the section being scanned */
  int sectBase;            /* 0x1a, 0xd or 0: the section's first row */
  char *textOfsArg;        /* the text offset passed on the stack */
  undefined1 segLo;        /* low byte of valueSeg */
  undefined1 segHi;        /* high byte of valueSeg */
  
  manage_drawLabelEndingAt((char *)CONCAT22(textSeg,textOfsArg),segLo,0xe0);
  manage_drawLabelEndingAt("Level 3",0xdc,0xe0);
  TextBlitY = TextBlitY + 0xc;
  if (*(char *)(bpArg + -0x15) == '\x04') {
    sectBase = 0x1a;
  }
  else if (*(char *)(bpArg + -0x15) == '\x03') {
    sectBase = 0xd;
  }
  else {
    sectBase = 0;
  }
  for (row = 0; row < 0xd; row = row + 1) {
    if (row + sectBase < 0x1e) {
      TextBlitX = 0x11;
      nameOfs = (row + sectBase) * 6;
      blitLabel((char *)*(uint16_t near *)((int)&GStructures[0].name + nameOfs),
                    (uint8_t *)
                    CONCAT22(Font02.ofs,
                             (uint8_t *)*(uint16_t near *)((int)&GStructures[0].name + 2 + nameOfs)),
                    Font02.seg,0xde);
      lVar1 = (long)(row + sectBase) * 6;
      valueSeg = (uint16_t)((ulong)lVar1 >> 0x10);
      nameOfs = manage_structureStat
                        (*(char *)(bpArg + 6),(&((unk01_t *)GStructures)->type)[(int)lVar1],
                         (int *)CONCAT22(_SS,(int *)(bpArg + -6)),
                         (int *)CONCAT22(_SS,(int *)(bpArg + -8)),
                         (int *)CONCAT22(_SS,(int *)(bpArg + -10)),
                         (int *)CONCAT22(_SS,(int *)(bpArg + -0xc)),
                         (int far *)0,(int far *)0,(int far *)0);
      *(int *)((char *)init_textFilename + bpArg) = nameOfs;
      if (*(int *)(bpArg + -0xc) == 0) {
        numText = litoa10((char *)(bpArg + -0x66),(long)CONCAT22(*(uint16_t *)((char *)init_textFilename + bpArg),
                                        _SS));
        segLo = (undefined1)valueSeg;
        segHi = (undefined1)((uint)valueSeg >> 8);
        manage_blitLabelRight((char *)CONCAT13(segHi,CONCAT12(segLo,numText)),100);
      }
      else {
        numText = stsprintf((char *)(bpArg + -0xb6),(char *)CONCAT22(0x52e5,_SS),
                               (char *)CONCAT22(*(uint16_t *)
                                                 ((char *)init_textFilename + bpArg),
                                                (char *)0x26510));
        segLo = (undefined1)valueSeg;
        segHi = (undefined1)((uint)valueSeg >> 8);
        manage_blitLabelRight((char *)CONCAT13(segHi,CONCAT12(segLo,numText)),100);
      }
      lVar1 = (long)(row + sectBase) * 6;
      valueSeg = (uint16_t)((ulong)lVar1 >> 0x10);
      if (*(char near *)((int)&GStructures[0].pad + (int)lVar1) != '\0') {
        if (*(int *)(bpArg + -0xe) == 0) {
          numText = litoa10((char *)(bpArg + -0x66),(long)CONCAT22(*(uint16_t *)(bpArg + -6),_SS));
          segLo = (undefined1)valueSeg;
          segHi = (undefined1)((uint)valueSeg >> 8);
          manage_blitLabelRight((char *)CONCAT13(segHi,CONCAT12(segLo,numText)),0x8c);
        }
        else {
          numText = stsprintf((char *)(bpArg + -0xb6),(char *)CONCAT22(0x52e5,_SS),
                                 (char *)CONCAT22(*(uint16_t *)(bpArg + -6),
                                                  (char *)0x26510));
          segLo = (undefined1)valueSeg;
          segHi = (undefined1)((uint)valueSeg >> 8);
          manage_blitLabelRight((char *)CONCAT13(segHi,CONCAT12(segLo,numText)),0x8c);
        }
        if (*(int *)(bpArg + -0x10) == 0) {
          numText = litoa10((char *)(bpArg + -0x66),(long)CONCAT22(*(uint16_t *)(bpArg + -8),_SS));
          segLo = (undefined1)valueSeg;
          segHi = (undefined1)((uint)valueSeg >> 8);
          manage_blitLabelRight((char *)CONCAT13(segHi,CONCAT12(segLo,numText)),0xb4);
        }
        else {
          numText = stsprintf((char *)(bpArg + -0xb6),(char *)CONCAT22(0x52e5,_SS),
                                 (char *)CONCAT22(*(uint16_t *)(bpArg + -8),
                                                  (char *)0x26510));
          segLo = (undefined1)valueSeg;
          segHi = (undefined1)((uint)valueSeg >> 8);
          manage_blitLabelRight((char *)CONCAT13(segHi,CONCAT12(segLo,numText)),0xb4);
        }
        if (*(int *)(bpArg + -0x12) == 0) {
          numText = litoa10((char *)(bpArg + -0x66),(long)CONCAT22(*(uint16_t *)(bpArg + -10),_SS));
          segLo = (undefined1)valueSeg;
          segHi = (undefined1)((uint)valueSeg >> 8);
          manage_blitLabelRight((char *)CONCAT13(segHi,CONCAT12(segLo,numText)),0xdc);
        }
        else {
          numText = stsprintf((char *)(bpArg + -0xb6),(char *)CONCAT22(0x52e5,_SS),
                                 (char *)CONCAT22(*(uint16_t *)(bpArg + -10),
                                                  (char *)0x26510));
          segLo = (undefined1)valueSeg;
          segHi = (undefined1)((uint)valueSeg >> 8);
          manage_blitLabelRight((char *)CONCAT13(segHi,CONCAT12(segLo,numText)),0xdc);
        }
      }
      TextBlitY = TextBlitY + 0xc;
    }
  }
  CurSfxType3 = 0x3c;
  entries.seg = (uint16_t)_SS;
  entries.ofs = bpArg - 0x142;
  valueSeg = ovc28_choosePagedEntry(entries,0x23,far_from_u32((uint32_t)(0x0)),0,0,0);
  *(undefined1 *)(bpArg + -0x15) = (char)valueSeg;
  keyboardInputMode = 0;
  if (((*(char *)(bpArg + -0x15) != '\0') && (*(char *)(bpArg + -0x15) != '\x01')) &&
     (*(char *)(bpArg + -0x15) != -2)) {
    manage_textAllProperty(0);   /* GUESS: the duplicate fragment below has no frame argument to forward */
    return;
  }
  if ((ScreenMode == '\0') && (*(char *)(bpArg + -0x15) != -2)) {
    manage_openTalkWindow();
  }
  if (*(char *)(bpArg + -0x15) == -2) {
    Cancelled = 1;
  }
  return;
}



/* 4d05:2b3e */

/* [R6] touches CurSfxType3, __C0_ASM_CopyRight */

uint16_t __cdecl16far manage_sfxTypeMenu()

{
  uint16_t inputRes;        /* ovr_ovc28_choosePagedEntry's result */
  int bpArg;
  int arg0;                 /* the caller's first argument */
  far_t entries;
  
  manage_highlightStructures(*(uint8_t *)(bpArg + 6),arg0);
  keyboardInputMode = 1;
  CurSfxType3 = 0x3c;
  entries.seg = _SS;
  entries.ofs = bpArg - 0x142;
  inputRes = ovc28_choosePagedEntry(entries,0x23,far_from_u32((uint32_t)(0x0)),(uint8_t *)(bpArg + -0x16),0,0);
  *(undefined1 *)(bpArg + -0x15) = (char)inputRes;
  keyboardInputMode = 0;
  if (((*(char *)(bpArg + -0x15) != '\0') && (*(char *)(bpArg + -0x15) != '\x01')) &&
     (*(char *)(bpArg + -0x15) != -2)) {
    manage_textAllProperty(0);   /* GUESS: the duplicate fragment below has no frame argument to forward */
    return;
  }
  if ((ScreenMode == '\0') && (*(char *)(bpArg + -0x15) != -2)) {
    manage_openTalkWindow();
  }
  if (*(char *)(bpArg + -0x15) == -2) {
    Cancelled = 1;
  }
  return;
}



/* 4d05:2bc4 */

/* Applies the damaged-structure highlight filter for a party/type and reports it. */

void __cdecl16far manage_highlightStructures(uint8_t partyIndex,int structType)

{
  char *className;
  char *sayText;
  uint16_t seedArg;
  uint16_t strSeg;
  uint16_t saySeg;
  int structIdx;
  int nameOfs;
  static char msg[64];   /* DGROUP-backed formatting buffer */
  uint16_t savedSeed;
  uint16_t savedSeed2;
  
  Highlight1 = (undefined1)structType;
  Highlight1 = partyIndex;
  if (ScreenMode != '\0') {
    stats_openCastlePanel();
  }
  savedSeed2 = GfxRndSeed;
  savedSeed = GfxRndSeed2;
  GfxRndSeed = Seed_2000_d1da;
  GfxRndSeed2 = Seed_2000_d1d8;
  ovc13_drawTerrainPanel();
  GfxRndSeed = savedSeed2;
  GfxRndSeed2 = savedSeed;
  Highlight1 = 0xff;
  Highlight1 = 0xff;
  if (structType == 0xfe) {
    if (partyIndex == 0xff) {
      say((char *)(char *)(dgroupStrings_5063 + 0x33E),
              0x2410);
    }
    else {
      seedArg = savedSeed;
      className = ovc22_className(partyIndex,0);
      saySeg = _DS;
      sayText = stsprintf(msg,(char *)CONCAT22(0x535b,_SS),
                             (char *)CONCAT22(*(uint16_t *)((uint)partyIndex * 4),
                                              (char *)0x26510),
                             ((uint16_t *)((uint)partyIndex * 4))[1],className,seedArg);
      say(sayText,saySeg);
    }
  }
  else {
    structIdx = 0;
    strSeg = savedSeed;
    while ((structIdx < 0x1e &&
           (strSeg = (uint16_t)((ulong)((long)structIdx * 6) >> 0x10),
           (uint)(&((unk01_t *)GStructures)->type)[(int)((long)structIdx * 6)] != structType))) {
      structIdx = structIdx + 1;
    }
    if (structIdx != 0x1e) {
      if (partyIndex == 0xff) {
        strSeg = (uint16_t)((ulong)((long)structIdx * 6) >> 0x10);
        nameOfs = (int)((long)nameOfs * 6);
        sayText = stsprintf(msg,(char *)CONCAT22(0x5323,_SS),
                               (char *)CONCAT22(*(uint16_t near *)((int)&GStructures[0].name + nameOfs),
                                                (char *)0x26510),
                               *(uint16_t near *)((int)&GStructures[0].name + 2 + nameOfs));
        say(sayText,strSeg);
      }
      else {
        className = ovc22_className(partyIndex,0);
        saySeg = (uint16_t)((ulong)((long)structIdx * 6) >> 0x10);
        nameOfs = (int)((long)nameOfs * 6);
        sayText = stsprintf(msg,(char *)CONCAT22(0x52ed,_SS),
                               (char *)CONCAT22(*(uint16_t near *)((int)&GStructures[0].name + nameOfs),
                                                (char *)0x26510),
                               *(uint16_t near *)((int)&GStructures[0].name + 2 + nameOfs),
                               *(uint16_t *)((uint)partyIndex * 4),
                               ((uint16_t *)((uint)partyIndex * 4))[1],className,strSeg);
        say(sayText,saySeg);
      }
    }
  }
  return;
}



/* 4d05:2d79 */

/* "Total population" panel for one leader: a filtered list of level bands (Done /
   Summary / All levels plus one entry per band), a header line naming the leader, a
   UNITS and a POPULATION column per band, and a menu returning the chosen entry.
   Re-derived from the image; the former body carried another screen's text code. */

char * __cdecl16far manage_textTotalPopulation(byte charIndex)

{
  far_t bands[24];
  far_t items[16];
  uint8_t bandCounts[7];
  uint8_t count;
  uint8_t extraBands;
  uint8_t sel;
  uint8_t result;
  uint8_t cls;
  char_sheet_t far *sheetPtr;
  char bandBuf[120];
  char textBuf[56];
  far_t list;
  uint16_t units;
  uint16_t population;
  uint16_t retVal;
  int itemCount;
  int bandIdx;
  int n;

  /* bands[12..23] are the twelve level labels; bands[0..11] the per-class continua
     (class 4, class 5, class 6 - four entries each, the last of 5 and 6 null). */
  memcpy(&bands[12],LevelBandLabels,0x30);
  memcpy(&bands[0],&LevelBandLabels[12],8 * 4);
  memcpy(&bands[8],LevelRangeLabels,4 * 4);
  memcpy(bandCounts,levelRangeTails,7);
  extraBands = 0;
  cls = 0;
  if (charIndex == 0xff) {
    count = 0xc;
  }
  else {
    cls = GLeaderSheets[charIndex]->cls;
    count = bandCounts[cls];
    if (cls >= 4) {
      extraBands = 1;
    }
  }
  items[0].ofs = (uint16_t)"Done";
  items[0].seg = _DS;
  items[1].ofs = (uint16_t)"Summary";
  items[1].seg = _DS;
  items[2].ofs = (uint16_t)(char *)(dgroupStrings_5063 + 0x48A);
  items[2].seg = _DS;
  itemCount = 3;
  for (n = 0; n < count; n++) {
    if (n >= 5 && extraBands) {
      items[itemCount] = bands[(cls - 4) * 4 + (n - 5)];
    }
    else {
      items[itemCount] = bands[12 + n];
    }
    itemCount = itemCount + 1;
  }
  sel = 2;
  manage_openTalkWindow();
  result = 0;
  for (;;) {
    if (sel == 2) {
      if (ScreenMode == 0) {
        manage_openTalkWindow();
      }
      TextBlitY = 0xc;
      TextBlitX = 0x11;
      if (charIndex == 0xff) {
        blitLabel((char far *)MK_FP(_DS,(uint16_t)(char *)(dgroupStrings_5063 + 0x495)),
                      (byte far *)MK_FP(Font02.seg,Font02.ofs),0xde,0x50);
      }
      else {
        sheetPtr = GLeaderSheets[charIndex];
        stsprintf((char far *)MK_FP(_SS,textBuf),
                      (char far *)MK_FP(_DS,(uint16_t)(char *)(dgroupStrings_5063 + 0x4A7)),
                      (char far *)MK_FP(GUnitDescriptions[cls].seg,GUnitDescriptions[cls].ofs),
                      (char far *)MK_FP(_DS,(uint16_t)manage_playerTitle(sheetPtr)),
                      (char far *)ovc45_compute9((char far *)MK_FP(_SS,bandBuf),
                                                    (char far *)sheetPtr,
                                                    (char far *)MK_FP(Font02.seg,Font02.ofs),
                                                    0x4b,3));
        blitLabel((char far *)MK_FP(_SS,textBuf),
                      (byte far *)MK_FP(Font02.seg,Font02.ofs),0xde,0x50);
      }
      TextBlitY = TextBlitY + 0xc;
      TextBlitX = (uint16_t)(0x89 -
                  (int)font_textWidth((char far *)MK_FP(_DS,(uint16_t)"UNITS"),
                                          (char far *)MK_FP(Font02.seg,Font02.ofs)));
      blitLabel((char far *)MK_FP(_DS,(uint16_t)"UNITS"),
                    (byte far *)MK_FP(Font02.seg,Font02.ofs),0xde,0xe0);
      TextBlitX = (uint16_t)(0xd4 -
                  (int)font_textWidth((char far *)MK_FP(_DS,(uint16_t)(char *)(dgroupStrings_5063 + 0x4CA)),
                                          (char far *)MK_FP(Font02.seg,Font02.ofs)));
      blitLabel((char far *)MK_FP(_DS,(uint16_t)(char *)(dgroupStrings_5063 + 0x4CA)),
                    (byte far *)MK_FP(Font02.seg,Font02.ofs),0xde,0xe0);
      TextBlitY = TextBlitY + 0xc;
      for (n = 0; n < count; n++) {
        TextBlitX = 0x11;
        if (n >= 5 && extraBands) {
          bandIdx = (cls - 4) * 4 + (n - 5);
        }
        else {
          bandIdx = 12 + n;
        }
        blitLabel((char far *)MK_FP(bands[bandIdx].seg,bands[bandIdx].ofs),
                      (byte far *)MK_FP(Font02.seg,Font02.ofs),0x13f,0xe0);
        manage_4d05_22cf_entry(charIndex,LevelRangeMin[n],LevelRangeMax[n],
                               &units,&population);
        stsprintf((char far *)MK_FP(_SS,textBuf),
                      (char far *)MK_FP(_DS,(uint16_t)"%d"),(uint16_t)units);
        TextBlitX = (uint16_t)(0x89 -
                    (int)font_textWidth((char far *)MK_FP(_SS,textBuf),
                                            (char far *)MK_FP(Font02.seg,Font02.ofs)));
        blitLabel((char far *)MK_FP(_SS,textBuf),
                      (byte far *)MK_FP(Font02.seg,Font02.ofs),0xde,0x50);
        stsprintf((char far *)MK_FP(_SS,textBuf),
                      (char far *)MK_FP(_DS,(uint16_t)"%d"),(uint16_t)population);
        TextBlitX = (uint16_t)(0xd4 -
                    (int)font_textWidth((char far *)MK_FP(_SS,textBuf),
                                            (char far *)MK_FP(Font02.seg,Font02.ofs)));
        blitLabel((char far *)MK_FP(_SS,textBuf),
                      (byte far *)MK_FP(Font02.seg,Font02.ofs),0xde,0x50);
        TextBlitY = TextBlitY + 0xc;
      }
    }
    else {
      keyboardInputMode = 1;
      if (sel == 3) {
        manage_applyUnitFilter(charIndex,0xfe,
                               (char far *)MK_FP(items[sel - 1].seg,items[sel - 1].ofs));
      }
      else {
        manage_applyUnitFilter(charIndex,(uint16_t)(sel - 4),
                               (char far *)MK_FP(items[sel - 1].seg,items[sel - 1].ofs));
      }
    }
    CurSfxType3 = 0x3c;
    list.ofs = (uint16_t)items;
    list.seg = _SS;
    retVal = (uint16_t)ovc28_choosePagedEntry(list,(uint16_t)itemCount,0,0,
                                                (uint8_t far *)&result);
    sel = (uint8_t)retVal;
    keyboardInputMode = 0;
    if (sel == 0 || sel == 1 || sel == 0xfe) {
      break;
    }
  }
  if (sel == 0xfe) {
    Cancelled = 1;
  }
  return (char *)(uint)retVal;
}


/* 4d05:330c */

/* Applies a party/type display filter to the unit list and reports which filter is active. */

void __cdecl16far manage_applyUnitFilter(uint8_t partyIndex,uint16_t unitType,char far *unitName)

{
  char *className;
  char *sayText;
  uint16_t saySeg;
  uint16_t seedCopy;
  static char msg[64];   /* DGROUP-backed formatting buffer */
  uint16_t savedSeed;
  uint16_t savedSeed3;
  
  unitTypeFilter = (undefined1)unitType;
  partyFilter = partyIndex;
  if (ScreenMode != '\0') {
    stats_openCastlePanel();
  }
  savedSeed3 = GfxRndSeed;
  savedSeed = GfxRndSeed2;
  GfxRndSeed = Seed_2000_d1da;
  GfxRndSeed2 = Seed_2000_d1d8;
  ovc13_drawTerrainPanel();
  GfxRndSeed = savedSeed3;
  GfxRndSeed2 = savedSeed;
  unitTypeFilter = 0xff;
  partyFilter = 0xff;
  if (unitType == 0xfe) {
    if (partyIndex == 0xff) {
      say((char *)(char *)(dgroupStrings_5063 + 0x501),0x2410);
    }
    else {
      seedCopy = savedSeed;
      className = ovc22_className(partyIndex,0);
      saySeg = _DS;
      sayText = stsprintf(msg,(char *)CONCAT22(0x5538,_SS),
                             (char *)CONCAT22(*(uint16_t *)((uint)partyIndex * 4),
                                              (char *)0x26510),
                             ((uint16_t *)((uint)partyIndex * 4))[1],className,seedCopy);
      say(sayText,saySeg);
    }
  }
  else if (partyIndex == 0xff) {
    seedCopy = savedSeed;
    sayText = stsprintf(msg,(char *)CONCAT22(0x55b0,_SS),
                           (char *)CONCAT22((char *)unitName,(char *)0x26510),
                           (*(uint16_t *)((uint8_t *)&(unitName) + 2)));
    say(sayText,seedCopy);
  }
  else {
    seedCopy = savedSeed;
    className = ovc22_className(partyIndex,0);
    saySeg = _DS;
    sayText = stsprintf(msg,(char *)CONCAT22(0x557d,_SS),
                           (char *)CONCAT22((char *)unitName,(char *)0x26510),
                           (*(uint16_t *)((uint8_t *)&(unitName) + 2)),*(uint16_t *)((uint)partyIndex * 4),
                           ((uint16_t *)((uint)partyIndex * 4))[1],className,seedCopy);
    say(sayText,saySeg);
  }
  return;
}


