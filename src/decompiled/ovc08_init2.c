/*
 * ovc08_init2.c - the software mouse cursor: saving/restoring the area under it when a
 * screen rectangle is redrawn, and polling the driver.
 * original: 3338:0000 - 3338:044e (9 functions)
 *
 * The cursor image is drawn by the video module (miceBlitAtSeg); the 17x17 area it covers
 * is kept in MiceSaveAreaVar.  MiceIndex selects the cursor shape, MiceOfsX/MiceOfsY are its
 * hot spot and MiceCursorW/MiceCursorH its size.
 */
#include "recovered.h"

#define VGA_SEG         0xA000
#define SCREEN_W        320
#define SAVE_W          17      /* the saved area is SAVE_W x SAVE_W pixels */


/* 3338:0000 */

/* Called before `rect` of the screen is redrawn: when the cursor overlaps it, put back the
   pixels saved under the cursor. */
void miceRestoreArea(brect_t far *rect)
{
  int x;
  int y;

  if (CFG_Mice != 0 && rect->seg == VGA_SEG) {
    MiceNeedsUpdate = 1;
    if ((int)MiceX + MiceCursorW[MiceIndex] - MiceOfsX[MiceIndex] >= rect->x &&
        (int)MiceY + MiceCursorH[MiceIndex] - MiceOfsY[MiceIndex] >= rect->y &&
        (int)MiceX - MiceOfsX[MiceIndex] <= rect->w &&
        (int)MiceY - MiceOfsY[MiceIndex] <= rect->h) {
      MiceFlag = 0;
      if (MiceProcessed) {
        x = MiceX - MiceOfsX[MiceIndex];
        y = MiceY - MiceOfsY[MiceIndex];
        if (x < 0) {
          x = 0;
        }
        if (y < 0) {
          y = 0;
        }
        miceBlitAtSeg(VGA_SEG, MiceSaveAreaVar, x, y);
        MiceProcessed = 0;
      }
    }
  }
}


/* 3338:00fe */

/* Save the part of `rect` covered by a cursor at (x, y) into MiceSaveAreaVar. */
void miceSaveArea(unsigned x, unsigned y, brect_t far *rect)
{
  int left;
  int top;
  int right;
  int bottom;
  unsigned w;
  unsigned h;
  char far *src;
  int save;
  unsigned row;

  if (rect->x < x) {
    left = x;
  } else {
    left = rect->x;
  }
  if (rect->y < y) {
    top = y;
  } else {
    top = rect->y;
  }
  if (rect->w > x + 16) {
    right = x + 16;
  } else {
    right = rect->w;
  }
  if (rect->h > y + 16) {
    bottom = y + 16;
  } else {
    bottom = rect->h;
  }
  if (left <= right && top <= bottom) {
    /* Borland MK_FP form: a _seg pointer plus a near offset */
    src = (char _seg *)rect->seg + (char near *)(left + top * SCREEN_W);
    save = (top - y) * SAVE_W + left - x;
    w = right - left + 1;
    h = bottom - top + 1;
    if (w > SAVE_W) {
      w = SAVE_W;
    }
    if (h > SAVE_W) {
      h = SAVE_W;
    }
    for (row = 0; row < h; row++) {
      memcpy(&MiceSaveAreaVar[save], src, w);
      src += SCREEN_W;
      save += SAVE_W;
    }
  }
}


/* 3338:0225 */

/* Move the driver's cursor to the software cursor's position when it changed. */
void miceUpdate(void)
{
  if (!MiceNeedsUpdate) {
    return;
  }
  miceSetPosition(MiceX << 1, MiceY);
  MiceNeedsUpdate = 0;
}


/* 3338:0256 */

/* Called after `rect` was drawn: redraw the cursor over it. */
void miceBlitRect(brect_t far *rect)
{
  int x;
  int y;

  if (CFG_Mice != 0) {
    if (rect->seg == VGA_SEG) {
      miceUpdate();
      if (MiceProcessed == 0) {
        videoMiceEvent(MiceX << 1, MiceY, 0);
      }
    } else {
      MiceNeedsUpdate = 1;
      x = MiceX - MiceOfsX[MiceIndex];
      y = MiceY - MiceOfsY[MiceIndex];
      if (x < 0) {
        x = 0;
      }
      if (y < 0) {
        y = 0;
      }
      if (x + 16 >= rect->x && rect->y <= y + 16 && rect->w >= x && rect->h >= y &&
          MiceProcessed) {
        miceSaveArea(x, y, rect);
        miceBlitAtSeg(rect->seg, MicePtrs[MiceIndex], x, y);
      }
    }
  }
}


/* 3338:034a */

void miceInit(void)
{
  printf("\r");
  if (CFG_Mice != 0) {
    if (miceInitDriver()) {
      stExit(0x84);
    }
    MiceX = 0;
    MiceY = 0;
  }
}


/* 3338:0388 */

/* Store the cursor position (or the position of a click the driver latched) and return the
   button bits (bit 0 also set for a latched click). */
int init2_pollMouse(int far *mouseX, int far *mouseY)
{
  unsigned char buttons;

  audio_scheduleAmbient();
  if (CFG_Mice == 0) {
    return 0;
  }
  buttons = init2_updateMouseButtons();
  if (MiceClick) {
    *mouseX = MiceClickX;
    *mouseY = MiceClickY;
    buttons |= 1;
    MiceClick = 0;
  } else {
    *mouseX = MiceX;
    *mouseY = MiceY;
  }
  return buttons;
}


/* 3338:0401 */

/* Forget the latched right/middle presses and reset the driver's press counters. */
void init2_clearButtonLatches(void)
{
  rightButtonLatch = 0;
  middleButtonLatch = 0;
  miceButton0PressStates();
}


/* 3338:0415 */

/* Latch the right and middle button presses into their flags and return the left button's. */
unsigned init2_updateMouseButtons(void)
{
  unsigned presses;

  presses = miceButton0PressStates();
  if (presses & 2) {
    rightButtonLatch = 1;
  }
  if (presses & 4) {
    middleButtonLatch = 1;
  }
  return presses & 1;
}


/* 3338:043e */

void clearMiceProcessed(void)
{
  MiceProcessed = 0;
}
