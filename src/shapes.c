/*
 * shapes.c, overlay 07 - clipped drawing primitives on top of the ovc01 driver.
 * original: 32c9:0000 - 32c9:06ef (5 functions)
 *
 * The clip rectangle is a brect_t: x/y are the top-left and w/h the bottom-right corner
 * (inclusive), seg is the 320x200 buffer the primitives draw into.
 */
#include "recovered.h"

#define SCREEN_H        200

/* Cohen-Sutherland outcode bits of shapes_clipAndDrawLine */
#define OUT_LEFT        1
#define OUT_TOP         2
#define OUT_RIGHT       4
#define OUT_BOTTOM      8


/* 32c9:0000 */

void shapes_swapWords(uint16_t far *wordA, uint16_t far *wordB)
{
  uint16_t tmp;

  tmp = *wordA;
  *wordA = *wordB;
  *wordB = tmp;
}


/* 32c9:0026 */

/* Returns the sign of its argument (-1, 0 or 1). */
int16_t shapes_signum(int16_t value)
{
  return value < 0 ? -1 : value > 0 ? 1 : 0;
}


/* 32c9:0044 */

/* Filled triangle clipped to `clip`.  A triangle wholly inside the clip rectangle goes to the
   driver's unclipped rasteriser.  Otherwise the vertices are sorted by y and two DDA edge
   walks fill the spans between the long edge (1-3) and the short edges (1-2, then 2-3); the
   spans are clipped by driver_fillSpan. */
void shapes_fillTriangle(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t x3, int16_t y3, int16_t colour,
                        brect_t far *clip)
{
  int16_t shortX;           /* x on the current short edge (1-2, then 2-3) */
  int16_t shortErr;
  int16_t longX;            /* x on the long edge (1-3) */
  int16_t longErr;
  int16_t y;
  int16_t tmp;
  int16_t shortStep;
  int16_t shortFrac;
  int16_t shortSign;
  int16_t longStep;
  int16_t longFrac;
  int16_t longSign;
  int16_t clipLeft;
  int16_t clipTop;
  int16_t clipRight;
  int16_t clipBottom;
  uint16_t clipSeg;

  clipLeft = clip->x1;
  clipTop = clip->y1;
  clipRight = clip->x2;
  clipBottom = clip->y2;
  clipSeg = clip->seg;
  if (x1 >= clipLeft && x1 <= clipRight && y1 >= clipTop && y1 <= clipBottom &&
      x2 >= clipLeft && x2 <= clipRight && y2 >= clipTop && y2 <= clipBottom &&
      x3 >= clipLeft && x3 <= clipRight && y3 >= clipTop && y3 <= clipBottom) {
    driver_fillTriangle(x1, y1, x2, y2, x3, y3, colour, clipSeg);
  } else {
    /* sort the vertices so that y1 <= y2 <= y3 */
    if (y1 > y2) {
      tmp = y1; y1 = y2; y2 = tmp;
      tmp = x1; x1 = x2; x2 = tmp;
    }
    if (y1 > y3) {
      tmp = y1; y1 = y3; y3 = tmp;
      tmp = x1; x1 = x3; x3 = tmp;
    }
    if (y2 > y3) {
      tmp = y2; y2 = y3; y3 = tmp;
      tmp = x2; x2 = x3; x3 = tmp;
    }
    /* skip a triangle wholly outside the clip rectangle */
    if (y1 <= clipBottom && y3 >= clipTop &&
        (x1 >= clipLeft || x2 >= clipLeft || x3 >= clipLeft) &&
        (x1 <= clipRight || x2 <= clipRight || x3 <= clipRight)) {
      if (y1 >= SCREEN_H) {
        printf("y1 %d yn %d y3 %d yx %d ", y1, clipTop, y3, clipBottom);
        biosReadKey();
      }

      longX = x1;
      if (y1 != y3) {
        longStep = (x3 - x1) / (y3 - y1);
        longFrac = abs((x3 - x1) % (y3 - y1));
        longSign = shapes_signum(x3 - x1);
        longErr = (y3 - y1) >> 1;
      }

      /* upper half: edge 1-2 against the long edge */
      shortX = x1;
      shortErr = (y2 - y1) >> 1;
      shortSign = shapes_signum(x2 - x1);
      if (y1 != y2) {
        shortStep = (x2 - x1) / (y2 - y1);
        shortFrac = abs((x2 - x1) % (y2 - y1));
      } else {
        shortStep = 0;
        shortFrac = 0;
      }
      for (y = y1; y < y2; y++) {
        if (y >= clipTop && y <= clipBottom) {
          driver_fillSpan(shortX, longX, y, colour, clip);
        }
        shortX += shortStep;
        shortErr += shortFrac;
        if (y2 - y1 <= shortErr) {
          shortX += shortSign;
          shortErr -= y2 - y1;
        }
        longX += longStep;
        longErr += longFrac;
        if (y3 - y1 <= longErr) {
          longX += longSign;
          longErr -= y3 - y1;
        }
      }

      /* lower half: edge 2-3 against the long edge */
      shortX = x2;
      shortErr = (y3 - y2) >> 1;
      shortSign = shapes_signum(x3 - x2);
      if (y2 != y3) {
        shortStep = (x3 - x2) / (y3 - y2);
        shortFrac = abs((x3 - x2) % (y3 - y2));
      } else {
        shortStep = 0;
        shortFrac = 0;
      }
      for (y = y2; y <= y3; y++) {
        if (y >= clipTop && y <= clipBottom) {
          driver_fillSpan(shortX, longX, y, colour, clip);
        }
        shortX += shortStep;
        shortErr += shortFrac;
        if (y3 - y2 <= shortErr) {
          shortX += shortSign;
          shortErr -= y3 - y2;
        }
        longX += longStep;
        longErr += longFrac;
        if (y3 - y1 <= longErr) {
          longX += longSign;
          longErr -= y3 - y1;
        }
      }
    }
  }
}


/* 32c9:03c4 */

/* Filled rectangle between two corners in any order, clipped to `clip`. */
void shapes_clipFillRect(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t colour, brect_t far *clip)
{
  int16_t tmp;

  if (x1 > x2) {
    tmp = x1; x1 = x2; x2 = tmp;
  }
  if (y1 > y2) {
    tmp = y1; y1 = y2; y2 = tmp;
  }
  if (clip->x1 > x1) {
    x1 = clip->x1;
  }
  if (clip->y1 > y1) {
    y1 = clip->y1;
  }
  if (clip->x2 < x2) {
    x2 = clip->x2;
  }
  if (clip->y2 < y2) {
    y2 = clip->y2;
  }
  if (x2 >= x1 && y2 >= y1) {
    driver_fillRect(x1, y1, x2, y2, colour, clip->seg);
  }
}


/* 32c9:0466 */

/* Line clipped to `clip` (Cohen-Sutherland); nothing is drawn when it lies wholly outside. */
void shapes_clipAndDrawLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t colour, brect_t far *clip)
{
  int16_t tmp;
  int16_t clipLeft;
  int16_t clipTop;
  int16_t clipRight;
  int16_t clipBottom;
  unsigned char inside;     /* both ends are inside */
  unsigned char bothOut;    /* both ends share an outside half-plane */
  unsigned char out1;       /* outcode of (x1,y1), the end being moved */
  unsigned char out2;       /* outcode of (x2,y2) */

  clipLeft = clip->x1;
  clipTop = clip->y1;
  clipRight = clip->x2;
  clipBottom = clip->y2;

  out1 = 0;
  if (x1 < clipLeft) {
    out1 += OUT_LEFT;
  }
  if (x1 > clipRight) {
    out1 += OUT_RIGHT;
  }
  if (y1 < clipTop) {
    out1 += OUT_TOP;
  }
  if (y1 > clipBottom) {
    out1 += OUT_BOTTOM;
  }
  out2 = 0;
  if (x2 < clipLeft) {
    out2 += OUT_LEFT;
  }
  if (x2 > clipRight) {
    out2 += OUT_RIGHT;
  }
  if (y2 < clipTop) {
    out2 += OUT_TOP;
  }
  if (y2 > clipBottom) {
    out2 += OUT_BOTTOM;
  }
  inside = !(out1 | out2);
  bothOut = out1 & out2;

  while (!bothOut && !inside) {
    if (!out1) {
      /* move the end that is outside into slot 1 */
      tmp = out1; out1 = out2; out2 = tmp;
      tmp = x1; x1 = x2; x2 = tmp;
      tmp = y1; y1 = y2; y2 = tmp;
    }
    if (out1 & OUT_LEFT) {
      y1 += (int32_t)(y2 - y1) * (int32_t)(clipLeft - x1) / (int32_t)(x2 - x1);
      x1 = clipLeft;
    } else if (out1 & OUT_TOP) {
      x1 += (int32_t)(x2 - x1) * (int32_t)(clipTop - y1) / (int32_t)(y2 - y1);
      y1 = clipTop;
    } else if (out1 & OUT_RIGHT) {
      y1 += (int32_t)(y2 - y1) * (int32_t)(clipRight - x1) / (int32_t)(x2 - x1);
      x1 = clipRight;
    } else if (out1 & OUT_BOTTOM) {
      x1 += (int32_t)(x2 - x1) * (int32_t)(clipBottom - y1) / (int32_t)(y2 - y1);
      y1 = clipBottom;
    }
    out1 = 0;
    if (x1 < clipLeft) {
      out1 += OUT_LEFT;
    }
    if (x1 > clipRight) {
      out1 += OUT_RIGHT;
    }
    if (y1 < clipTop) {
      out1 += OUT_TOP;
    }
    if (y1 > clipBottom) {
      out1 += OUT_BOTTOM;
    }
    inside = !(out1 | out2);
    bothOut = out1 & out2;
  }
  if (inside) {
    driver_drawLine(x1, y1, x2, y2, colour, clip->seg);
  }
}
