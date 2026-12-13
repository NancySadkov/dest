/*
 * ovc08_init2.c - recovered from STRONG.EXE
 * memory block: OVC08_init2.c
 * range: 3338:0000 - 3338:048f
 * functions: 9
 */
#include "recovered.h"


/* 3338:0000 */

void __cdecl16far miceRestoreArea(brect_t far *br, uint16_t arg2)

{
  int dst_x;
  int dst_y;
  
  if ((((CFG_Mice != 0) && (br->seg == 0xa000)) &&
      (MiceNeedsUpdate = 1,
      br->x <= (int)((MiceX + *(int *)(MiceIndex * 2 + 0x4be)) - *(int *)(&MiceOfsX[MiceIndex]))))
     && (((br->y <= (int)((MiceY + *(int *)(MiceIndex * 2 + 0x4c6)) -
                         *(int *)(&MiceOfsY[MiceIndex])) &&
          ((int)(MiceX - *(int *)(&MiceOfsX[MiceIndex])) <= br->w)) &&
         (((int)(MiceY - *(int *)(&MiceOfsY[MiceIndex])) <= br->h &&
          (MiceFlag = 0, MiceProcessed != '\0')))))) {
    dst_x = MiceX - *(int *)(&MiceOfsX[MiceIndex]);
    dst_y = MiceY - *(int *)(&MiceOfsY[MiceIndex]);
    if (dst_x < 0) {
      dst_x = 0;
    }
    if (dst_y < 0) {
      dst_y = 0;
    }
    miceBlitAtSeg(0xa000,far_from_u32((uint32_t)(0x224a0000)),dst_x,dst_y);
    MiceProcessed = '\0';
  }
  return;
}



/* 3338:00fe */

/* Saves the area covered by mice */

void __cdecl16far miceSaveArea(uint x,uint y,brect_t *br,uint16_t arg4)

{
  uint16_t brSeg;
  char *saveOfs;
  uint16_t j;
  uint16_t src;
  uint16_t h;
  uint16_t w;
  int y2;
  int x2;
  uint16_t sy;
  uint16_t sx;
  
  if ((uint)br->x < x) {
    sx = x;
  }
  else {
    sx = br->x;
  }
  if ((uint)br->y < y) {
    sy = y;
  }
  else {
    sy = br->y;
  }
  if (x + 0x10 < (uint)br->w) {
    x2 = x + 0x10;
  }
  else {
    x2 = br->w;
  }
  if (y + 0x10 < (uint)br->h) {
    y2 = y + 0x10;
  }
  else {
    y2 = br->h;
  }
  if (((int)sx <= x2) && ((int)sy <= y2)) {
    src = sx + sy * 0x140;
    brSeg = br->seg;
    saveOfs = (char *)(((sy - y) * 0x11 + sx) - x);
    w = (x2 - sx) + 1;
    h = (y2 - sy) + 1;
    if (0x11 < w) {
      w = 0x11;
    }
    if (0x11 < h) {
      h = 0x11;
    }
    for (j = 0; j < h; j = j + 1) {
      _fmemmove((char far *)MK_FP(0x224a,saveOfs),(char far *)MK_FP(brSeg,src),w);
      src = src + 0x140;
      saveOfs = saveOfs + 0x11;
    }
  }
  return;
}



/* 3338:0225 */

void __cdecl16far miceUpdate(void)

{
  if (MiceNeedsUpdate != '\0') {
    miceSetPosition(MiceX << 1,MiceY);
    MiceNeedsUpdate = '\0';
  }
  return;
}



/* 3338:0256 */

void __cdecl16far miceBlitRect(brect_t *br,uint16_t arg2)

{
  uint16_t dst_x;
  uint16_t dst_y;
  uint16_t arg06;
  far_t src;
  
  if (CFG_Mice != 0) {
    if (br->seg == 0xa000) {
      miceUpdate();
      if (MiceProcessed == '\0') {
        videoMiceEvent(MiceX << 1,MiceY,0);
      }
    }
    else {
      MiceNeedsUpdate = 1;
      dst_x = MiceX - *(int *)(&MiceOfsX[MiceIndex]);
      dst_y = MiceY - *(int *)(&MiceOfsY[MiceIndex]);
      if ((int)dst_x < 0) {
        dst_x = 0;
      }
      if ((int)dst_y < 0) {
        dst_y = 0;
      }
      if ((((br->x <= (int)(dst_x + 0x10)) && (br->y <= (int)(dst_y + 0x10))) &&
          ((int)dst_x <= br->w)) && (((int)dst_y <= br->h && (MiceProcessed != '\0')))) {
        miceSaveArea(dst_x,dst_y,br,arg06);
        src.seg = *(uint16_t near *)((int)&MicePtrs.seg + MiceIndex * 4);
        src.ofs = ((far_t *)&MicePtrs + MiceIndex)->ofs;
        miceBlitAtSeg(br->seg,src,dst_x,dst_y);
      }
    }
  }
  return;
}



/* 3338:034a */

void __cdecl16far miceInit(void)

{
  uint8_t error;
  
  printf("\r");
  if (CFG_Mice != 0) {
    error = miceInitDriver();
    if ((bool)error) {
                    /* WARNING: Subroutine does not return */
      stExit(0x84);
    }
    MiceX = 0;
    MiceY = 0;
  }
  return;
}



/* 3338:0388 */

/* [R6] touches CFG_Mice, MiceClick */

byte __cdecl16far init2_pollMouse(uint16_t *mouseX,uint16_t *mouseY,uint16_t arg3)

{
  byte btnMask;             /* the button mask the function returns */
  uint btnRes;              /* init2_updateMouseButtons' result */
  uint16_t dstSegArg;       /* the segment of the caller's mouse pair */
  
  audio_scheduleAmbient();
  if (CFG_Mice == 0) {
    btnMask = 0;
  }
  else {
    btnRes = init2_updateMouseButtons();
    btnMask = (byte)btnRes;
    if (MiceClick == '\0') {
      *(uint16_t *)CONCAT22((uint16_t *)mouseY,mouseX) = MiceX;
      *(uint16_t *)CONCAT22(dstSegArg,(*(uint16_t *)((uint8_t *)&(mouseY) + 2))) = MiceY;
    }
    else {
      *(uint16_t *)CONCAT22((uint16_t *)mouseY,mouseX) = MiceClickX;
      *(uint16_t *)CONCAT22(dstSegArg,(*(uint16_t *)((uint8_t *)&(mouseY) + 2))) = MiceClickY;
      btnMask = btnMask | 1;
      MiceClick = '\0';
    }
  }
  return btnMask;
}



/* 3338:0401 */

/* [R1] forwards to ovr_miceButton0PressStates */

void __cdecl16far ovr_miceButton0PressStates_entry(void)

{
  rightButtonLatch = 0;
  middleButtonLatch = 0;
  miceButton0PressStates();
  return;
}



/* 3338:0415 */

/* Latches the secondary mouse buttons into their flags and returns the primary button state. */

uint __cdecl16far init2_updateMouseButtons(void)

{
  uint16_t pressStates;
  
  pressStates = miceButton0PressStates();
  if ((pressStates & 2) != 0) {
    rightButtonLatch = 1;
  }
  if ((pressStates & 4) != 0) {
    middleButtonLatch = 1;
  }
  return pressStates & 1;
}



/* 3338:043e */

/* resets MiceProcessed to 0 */

void __cdecl16far clearMiceProcessed(void)

{
  MiceProcessed = 0;
  return;
}


