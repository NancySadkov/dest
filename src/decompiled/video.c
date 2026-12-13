/*
 * video.c - the mouse cursor: hit testing for the cursor shape, and drawing the 17x17
 * cursor image over a saved background on the VGA screen.
 * original: 13aa:000b - 13aa:0591 (6 functions)
 *
 * videoMiceEvent runs inside the INT 33h event handler (mouseasm.asm).
 */
#include "recovered.h"

#define SCREEN_SEG      0xa000
#define SCREEN_W        320
#define SCREEN_MAX_X    319
#define SCREEN_MAX_Y    199
#define CURSOR_SIZE     17      /* cursor images and the saved background are 17x17 */

/* the map view inside the screen */
#define VIEW_LEFT       0xc
#define VIEW_TOP        7
#define VIEW_RIGHT      0xde
#define VIEW_BOTTOM     0x96

/* the panel area at the top right */
#define PANEL_LEFT      0xef
#define PANEL_RIGHT     0x134
#define PANEL_BOTTOM    0x36

/* cursor shapes (MiceIndex) */
#define CURSOR_ARROW    0
#define CURSOR_GROUND   1       /* over the visible terrain */
#define CURSOR_UNIT     2       /* over a unit */
#define CURSOR_POINT    3       /* elsewhere in the view, or over the panel */

#define MICE_LEFT_PRESS 2       /* INT 33h condition bit */

#define NO_AGENT        (-1)

#define MICE_IMAGE(i) MicePtrs[i]


/* 13aa:000b */

/* 1 when view point (x, y) lies on the terrain drawn for map column x. */
unsigned char video_pointInButton(int x, int y)
{
  if (columnScreenY[x - VIEW_LEFT] > (unsigned)(y + 7)
      && columnScreenY[x - VIEW_LEFT] <= (unsigned)(y + 0x39)
      && x >= 9 && x <= 200) {
    return 1;
  }
  return 0;
}


/* 13aa:005b */

/* The first agent whose current sprite frame covers view point (x, y), or NO_AGENT. */
int video_findAgentAt(int x, int y)
{
  int left;
  int right;
  int top;
  int bottom;
  anm_t far *frame;
  anm_t far * far *frames;
  int i;

  for (i = 0; i < AgntCount; i++) {
    frames = (anm_t far * far *)Agnts[i].frames;
    frame = frames[Agnts[i].frameIndex];
    left = Agnts[i].screenX - frame->halfWidth - VIEW_LEFT;
    right = Agnts[i].screenX + frame->halfWidth - VIEW_LEFT;
    bottom = Agnts[i].screenY - VIEW_TOP;
    top = Agnts[i].screenY - frame->y - VIEW_TOP;
    if (x >= left && x <= right && y >= top && y <= bottom) {
      return i;
    }
  }
  return NO_AGENT;
}


/* 13aa:0165 */

/* The cursor shape for the current mouse position. */
unsigned char video_toolbarHit(void)
{
  int agent;

  if (!MiceUnkState) {
    return CURSOR_ARROW;
  }
  if (MouseX >= VIEW_LEFT && MouseX <= VIEW_RIGHT && MouseY >= VIEW_TOP && MouseY <= VIEW_BOTTOM) {
    if (GOngoingBattle) {
      return CURSOR_POINT;
    }
    agent = video_findAgentAt(MouseX - VIEW_LEFT, MouseY - VIEW_TOP);
    if (agent != NO_AGENT) {
      return CURSOR_UNIT;
    }
    if (video_pointInButton(MouseX - VIEW_LEFT, MouseY - VIEW_TOP)) {
      return CURSOR_GROUND;
    }
    return CURSOR_POINT;
  }
  if (MouseX >= PANEL_LEFT && MouseX <= PANEL_RIGHT && MouseY >= VIEW_TOP
      && MouseY <= PANEL_BOTTOM) {
    return CURSOR_POINT;
  }
  return CURSOR_ARROW;
}


/* 13aa:0266 */

/* Save the screen area under a cursor at (x, y) of screen segment `seg` into
   MiceSaveAreaVar, clipped to the screen. */
void video_copyScreenTile(unsigned seg, int x, int y)
{
  unsigned w;
  unsigned h;
  unsigned row;
  unsigned char far *src;
  unsigned srcOfs;
  unsigned dstOfs;

  src = MK_FP(seg, x + y * SCREEN_W);
  srcOfs = 0;
  dstOfs = 0;
  w = SCREEN_MAX_X - x + 1;
  h = SCREEN_MAX_Y - y + 1;
  if (w > CURSOR_SIZE) {
    w = CURSOR_SIZE;
  }
  if (h > CURSOR_SIZE) {
    h = CURSOR_SIZE;
  }
  for (row = 0; row < h; row++) {
    memcpy(MiceSaveAreaVar + dstOfs, src + srcOfs, w);
    srcOfs += SCREEN_W;
    dstOfs += CURSOR_SIZE;
  }
}


/* 13aa:02ec */

/* Draw the 17x17 image `image` (colour 0 transparent) at (x, y) of screen segment `seg`,
   clipped to the screen. */
void miceBlitAtSeg(unsigned seg, unsigned char far *image, int x, int y)
{
  unsigned w;
  unsigned h;
  unsigned row;
  unsigned char far *dst;
  unsigned dstOfs;
  unsigned srcOfs;

  dst = MK_FP(seg, x + y * SCREEN_W);
  dstOfs = 0;
  srcOfs = 0;
  w = SCREEN_MAX_X - x + 1;
  h = SCREEN_MAX_Y - y + 1;
  if (w > CURSOR_SIZE) {
    w = CURSOR_SIZE;
  }
  if (h > CURSOR_SIZE) {
    h = CURSOR_SIZE;
  }
  for (row = 0; row < h; row++) {
    blitTillAlpha(dst + dstOfs, image + srcOfs, w);
    dstOfs += SCREEN_W;
    srcOfs += CURSOR_SIZE;
  }
}


/* 13aa:0372 */

/* Mouse event from the driver (x in half pixels).  A left press records the click position;
   a move redraws the cursor at its new position and shape, unless a redraw is already in
   progress. */
void videoMiceEvent(int x, int y, unsigned char mask)
{
  unsigned char shape;
  int oldX;
  int oldY;
  int curX;
  int curY;

  if (mask & MICE_LEFT_PRESS) {
    MiceClickX = MiceX;
    MiceClickY = MiceY;
    MiceClick = 1;
    return;
  }
  if (MiceNeedsUpdate) {
    return;
  }
  MiceNeedsUpdate = 1;
  oldX = MiceX;
  oldY = MiceY;
  MiceX = x >> 1;
  MiceY = y;
  if (MiceX < 0) {
    MiceX = 0;
  }
  if (MiceX > SCREEN_MAX_X) {
    MiceX = SCREEN_MAX_X;
  }
  if (MiceY < 0) {
    MiceY = 0;
  }
  if (MiceY > SCREEN_MAX_Y) {
    MiceY = SCREEN_MAX_Y;
  }
  shape = video_toolbarHit();
  if (MiceProcessed && MiceX == oldX && MiceY == oldY && shape == MiceIndex) {
    MiceNeedsUpdate = 0;
    return;
  }
  MiceFlag = 1;
  if (MiceProcessed) {
    curX = oldX - MiceOfsX[MiceIndex];
    curY = oldY - MiceOfsY[MiceIndex];
    if (curX < 0) {
      curX = 0;
    }
    if (curY < 0) {
      curY = 0;
    }
    miceBlitAtSeg(SCREEN_SEG, MiceSaveAreaVar, curX, curY);
  }
  MiceIndex = shape;
  curX = MiceX - MiceOfsX[MiceIndex];
  curY = MiceY - MiceOfsY[MiceIndex];
  if (curX < 0) {
    curX = 0;
  }
  if (curY < 0) {
    curY = 0;
  }
  video_copyScreenTile(SCREEN_SEG, curX, curY);
  miceBlitAtSeg(SCREEN_SEG, MICE_IMAGE(MiceIndex), curX, curY);
  MiceProcessed = 1;
  MiceNeedsUpdate = 0;
}
