/*
 * ovc06_blit.c - stash graphics: run-length encoding and clipped, scaled and shaded drawing.
 * original: 317e:0000 - 317e:14af (17 functions)
 *
 * A graphic (stg_t) is a stack of rle_line rows.  Screens are 320x200 byte buffers addressed by
 * segment; a brect_t is a clip rectangle {x1, y1, x2, y2} inside the screen `seg`.
 *
 * Scaled drawing uses lineMaskTable[scale - 1] (scale 1..16, 16 = full size): a 16-bit pattern
 * whose set bits pick the source rows (and, in masked_memcpy, the source columns) to keep.
 */
#include "recovered.h"

#define SCREEN_W        320
#define FULL_SCALE      0x10
#define ROW_BUF         320

/* An rle row decoder (unrle, unrle_mirror): returns the bytes consumed. */
typedef int (*rowdecoder_t)(unsigned char far *src, unsigned char far *dst, unsigned n);

/* The byte at offset `ofs` of the screen segment `seg`. */
#define SCREEN_PTR(seg, ofs) \
  ((unsigned char far *)((char _seg *)(seg) + (char near *)(ofs)))

/* The row pattern of a scale (1..16). */
#define SCALE_MASK(scale)       (lineMaskTable[(scale) - 1])

/* GrayscalePalette, viewed as the 256-byte remap table it points to. */
#define GRAY_REMAP      (*(unsigned char far * far *)&GrayscalePalette)


/* 317e:0000 */

/* Encode the rectangle (sx, sy)-(ex, ey) of the 320-wide image `src` into a new graphic whose
   stg_t header ends `hdrsz` - 1 bytes into the block (hdrsz = 10 for a plain graphic). */
void far *stshRleSub(unsigned char far *src, unsigned sx, unsigned sy, unsigned ex, unsigned ey,
                     unsigned hdrsz)
{
  stg_t far *gfx;
  unsigned char far *start;
  unsigned char far *row;
  unsigned char far *dst;
  void far *block;
  unsigned written;
  unsigned width;
  long maxSize;
  register unsigned rows;

  /* worst case: every row one literal run per 128 pixels plus the terminator */
  maxSize = ((ex - sx) + ((ex - sx + 1) >> 7) + 2) * (ey - sy + 1);
  block = stshAlloc(maxSize + hdrsz - 1);
  gfx = (stg_t far *)((char far *)block + hdrsz - 10);
  row = src + (sx + sy * SCREEN_W);
  dst = gfx->data;
  start = dst;
  width = ex - sx + 1;
  rows = ey - sy + 1;
  while (rows--) {
    dst += rle_line(row, dst, width);
    row += SCREEN_W;
  }
  written = (unsigned long)FP_OFF(dst) - FP_OFF(start);
  if (written > maxSize) {
    stExit(5);
  }
  gfx->sz = written;
  gfx->w = width;
  gfx->h = ey - sy + 1;
  gfx->type = STG_RLE;
  return stshRealloc(block, written + hdrsz - 1);
}


/* 317e:0148 */

/* Cut the rectangle (sx, sy)-(ex, ey) out of the 320-wide image `src` as a new graphic. */
stg_t far *stshRleCut(unsigned char far *src, unsigned sx, unsigned sy, unsigned ex, unsigned ey)
{
  return stshRleSub(src, sx, sy, ex, ey, 10);
}


/* 317e:0168 */

/* As stshRleCut, with the hot spot (ox, oy). */
stgo_t far *stshRleType2(unsigned char far *src, unsigned sx, unsigned sy, unsigned ex,
                         unsigned ey, int ox, int oy)
{
  stgo_t far *gfx;

  gfx = stshRleSub(src, sx, sy, ex, ey, 15);
  gfx->ox = ox;
  gfx->oy = oy;
  gfx->type = STG_RLE_ORIGIN;
  return gfx;
}


/* 317e:01b2 */

/* Draw `gfx` opaquely at `dst` (no clipping). */
void blitLoadRleGfx(stg_t far *gfx, unsigned char far *dst)
{
  unsigned char far *src;
  unsigned rows;

  if (gfx != NULL) {
    if (!gfx->type) {
      gfx = stshLoadGfx((cte_t far *)gfx);
    }
    if (gfx->type != STG_RLE) {
      stExit(0x1A);
    }
    src = gfx->data;
    rows = gfx->h;
    while (rows--) {
      src += rle_blit_decode(src, dst, gfx->w);
      dst += SCREEN_W;
    }
  }
}


/* 317e:0239 */

/* Draw a loaded `gfx` at `dst` (no clipping); colour 0 is transparent when `transparent`. */
void drawGfx(stg_t far *gfx, unsigned char far *dst, unsigned char transparent)
{
  unsigned char far *src;
  unsigned rows;

  if (!transparent) {
    blitLoadRleGfx(gfx, dst);
  } else if (gfx != NULL) {
    src = gfx->data;
    for (rows = gfx->h; rows != 0; rows--) {
      src += drawLine2(src, dst, gfx->w);
      dst += SCREEN_W;
    }
  }
}


/* 317e:02a9 */

/* Draw `gfx` with its top left corner at (x, y), clipped to `rect`; colour 0 is transparent.
   `mirror` draws it flipped left to right (the clipped path only). */
void blitGfx10(stg_t far *gfx, int x, int y, brect_t far *rect, unsigned char mirror)
{
  rowdecoder_t decode;
  int left;
  int top;
  int right;
  int bottom;
  int skip;
  int width;
  int rows;
  unsigned char far *dst;
  unsigned char far *src;
  int rx1;
  int ry1;
  int rx2;
  int ry2;
  unsigned char row[ROW_BUF];
  int i;

  if (gfx == NULL) {
    return;
  }
  if (!gfx->type) {
    gfx = stshLoadGfx((cte_t far *)gfx);
  }
  if (gfx->type != STG_RLE) {
    stExit(0x1A);
  }
  rx1 = rect->x;
  ry1 = rect->y;
  rx2 = rect->w;
  ry2 = rect->h;
  if (x >= rx1 && y >= ry1 && (int)(x + gfx->w - 1) <= rx2 && (int)(y + gfx->h - 1) <= ry2) {
    drawGfx(gfx, SCREEN_PTR(rect->seg, x + y * SCREEN_W), mirror);
    return;
  }
  if (!mirror) {
    decode = unrle;
  } else {
    decode = unrle_mirror;
  }
  if ((int)(x + gfx->w - 1) < rx1) {
    return;
  }
  if (x > rx2) {
    return;
  }
  if (rx1 > x) {
    left = rx1;
    skip = rx1 - x;
  } else {
    left = x;
    skip = 0;
  }
  if ((int)(x + gfx->w - 1) <= rx2) {
    right = x + gfx->w - 1;
  } else {
    right = rx2;
  }
  width = right - left + 1;
  if (ry1 > y) {
    top = ry1;
  } else {
    top = y;
  }
  if ((int)(y + gfx->h - 1) <= ry2) {
    bottom = y + gfx->h - 1;
  } else {
    bottom = ry2;
  }
  rows = bottom - y + 1;
  dst = SCREEN_PTR(rect->seg, left + top * SCREEN_W);
  src = gfx->data;
  for (i = 0; i < rows && i + y <= ry2; i++) {
    src += decode(src, row, gfx->w);
    if (i + y >= ry1) {
      blitTillAlpha(dst, row + skip, width);
      dst += SCREEN_W;
    }
  }
}


/* 317e:04c2 */

/* Draw `gfx` opaquely with its top left corner at (x, y), clipped to `rect`. */
void blit_clipBlitGfx(stg_t far *gfx, int x, int y, brect_t far *rect)
{
  int left;
  int top;
  int right;
  int bottom;
  int skip;
  int width;
  int rows;
  unsigned char far *dst;
  unsigned char far *src;
  int rx1;
  int ry1;
  int rx2;
  int ry2;
  unsigned char row[ROW_BUF];
  int i;

  if (gfx == NULL) {
    return;
  }
  if (!gfx->type) {
    gfx = stshLoadGfx((cte_t far *)gfx);
  }
  if (gfx->type != STG_RLE) {
    stExit(0x1A);
  }
  rx1 = rect->x;
  ry1 = rect->y;
  rx2 = rect->w;
  ry2 = rect->h;
  if (x >= rx1 && y >= ry1 && (int)(x + gfx->w - 1) <= rx2 && (int)(y + gfx->h - 1) <= ry2) {
    drawGfx(gfx, SCREEN_PTR(rect->seg, x + y * SCREEN_W), 0);
    return;
  }
  if ((int)(x + gfx->w - 1) < rx1) {
    return;
  }
  if (x > rx2) {
    return;
  }
  if (rx1 > x) {
    left = rx1;
    skip = rx1 - x;
  } else {
    left = x;
    skip = 0;
  }
  if ((int)(x + gfx->w - 1) <= rx2) {
    right = x + gfx->w - 1;
  } else {
    right = rx2;
  }
  width = right - left + 1;
  if (ry1 > y) {
    top = ry1;
  } else {
    top = y;
  }
  if ((int)(y + gfx->h - 1) <= ry2) {
    bottom = y + gfx->h - 1;
  } else {
    bottom = ry2;
  }
  rows = bottom - y + 1;
  dst = SCREEN_PTR(rect->seg, left + top * SCREEN_W);
  src = gfx->data;
  for (i = 0; i < rows && i + y <= ry2; i++) {
    src += unrle(src, row, gfx->w);
    if (i + y >= ry1) {
      memcpy(dst, row + skip, width);
      dst += SCREEN_W;
    }
  }
}


/* 317e:06bc */

/* Draw `gfx` at (x, y) scaled by `scale`/16 (0 draws nothing), clipped to `rect`; colour 0 is
   transparent.  `mirror` flips it left to right. */
void blitGfxN(stg_t far *gfx, int x, int y, brect_t far *rect, unsigned char scale,
              unsigned char mirror)
{
  rowdecoder_t decode;
  unsigned i;
  int skip;
  int width;
  int left;
  int rx1;
  int ry1;
  int rx2;
  int ry2;
  unsigned char far *dst;
  unsigned char far *src;
  unsigned char row[ROW_BUF];
  unsigned bit;
  unsigned dy;

  if (gfx == NULL) {
    return;
  }
  if (!scale) {
    return;
  }
  if (!gfx->type) {
    gfx = stshLoadGfx((cte_t far *)gfx);
  }
  if (gfx->type != STG_RLE) {
    stExit(0x1A);
  }
  if (scale >= FULL_SCALE) {
    blitGfx10(gfx, x, y, rect, mirror);
    return;
  }
  rx1 = rect->x;
  ry1 = rect->y;
  rx2 = rect->w;
  ry2 = rect->h;
  if (x >= rx1) {
    left = x;
    skip = 0;
  } else {
    left = rx1;
    skip = rx1 - x;
  }
  width = rx2 - left + 1;
  if (width <= 0) {
    return;
  }
  left += y * SCREEN_W;
  dst = SCREEN_PTR(rect->seg, left);
  bit = 1;
  if (!mirror) {
    decode = unrle;
  } else {
    decode = unrle_mirror;
  }
  src = gfx->data;
  dy = y;
  for (i = 0; i < gfx->h && dy <= ry2; i++) {
    src += decode(src, row, gfx->w);
    if (SCALE_MASK(scale) & bit) {
      if (dy >= ry1) {
        masked_memcpy(dst, row, skip, gfx->w, width, SCALE_MASK(scale));
      }
      dst += SCREEN_W;
      dy++;
    }
    if (bit == 0x8000) {
      bit = 1;
    } else {
      bit <<= 1;
    }
  }
}


/* 317e:0879 */

/* Dither `count` pixels: each nonzero pixel becomes `value` with a chance of (chance + 1)/256,
   otherwise 0. */
void blit_ditherFill(unsigned char far *buf, unsigned count, unsigned char value,
                     unsigned char chance)
{
  while (count--) {
    if (*buf != 0) {
      if ((unsigned char)randBelow(256) <= chance) {
        *buf = value;
      } else {
        *buf = 0;
      }
    }
    buf++;
  }
}


/* 317e:08ba */

/* Remap `count` pixels through the grey ramp. */
void copyGrayscalePalette(unsigned char far *buf, int count)
{
  while (count--) {
    *buf = GRAY_REMAP[*buf];
    buf++;
  }
}


/* 317e:08ed */

/* Draw the hot-spot graphic `gfx` (stgo_t) at (x, y) scaled by `scale`/16, clipped to `rect`,
   with every row shaded first: through the grey ramp when `fill` is 0xFF, otherwise dithered
   by driver_scan1 (`fill`, `threshold`, from GfxRndBytes starting at `index`). */
void gfxRlePrepare(stgo_t far *gfx, int x, int y, brect_t far *rect, unsigned char scale,
                   unsigned char mirror, unsigned char fill, unsigned char threshold,
                   unsigned char index)
{
  rowdecoder_t decode;
  unsigned i;
  unsigned skip;
  int width;
  int left;
  int rx1;
  int ry1;
  int rx2;
  int ry2;
  unsigned char far *dst;
  unsigned char far *src;
  unsigned char row[ROW_BUF];
  unsigned bit;
  unsigned dy;

  if (gfx == NULL) {
    return;
  }
  if (!scale) {
    return;
  }
  if (!gfx->type) {
    gfx = stshLoadGfx((cte_t far *)gfx);
  }
  if (gfx->type != STG_RLE_ORIGIN) {
    stExit(0x1A);
  }
  rx1 = rect->x;
  ry1 = rect->y;
  rx2 = rect->w;
  ry2 = rect->h;
  if (!mirror) {
    x -= (scale * gfx->ox) >> 4;
  } else {
    x -= (scale * (gfx->img.w - 1 - gfx->ox)) >> 4;
  }
  y -= (scale * gfx->oy) >> 4;
  if (x >= rx1) {
    left = x;
    skip = 0;
  } else {
    left = rx1;
    skip = rx1 - x;
    if (gfx->img.w <= skip) {
      return;
    }
  }
  width = rx2 - left + 1;
  if (width <= 0) {
    return;
  }
  left += y * SCREEN_W;
  dst = SCREEN_PTR(rect->seg, left);
  bit = 1;
  if (!mirror) {
    decode = unrle;
  } else {
    decode = unrle_mirror;
  }
  src = gfx->img.data;
  if (fill != 0xFF) {
    for (dy = y, i = 0; i < gfx->img.h && dy <= ry2; i++) {
      src += decode(src, row, gfx->img.w);
      if (SCALE_MASK(scale) & bit) {
        if (dy >= ry1) {
          driver_scan1(row + skip, gfx->img.w - skip, fill, threshold, GfxRndBytes, index);
          index += gfx->img.w - skip;
          masked_memcpy(dst, row, skip, gfx->img.w, width, SCALE_MASK(scale));
        }
        dst += SCREEN_W;
        dy++;
      }
      if (bit == 0x8000) {
        bit = 1;
      } else {
        bit <<= 1;
      }
    }
  } else {
    for (dy = y, i = 0; i < gfx->img.h && dy <= ry2; i++) {
      src += decode(src, row, gfx->img.w);
      if (SCALE_MASK(scale) & bit) {
        if (dy >= ry1) {
          copyGrayscalePalette(row + skip, gfx->img.w - skip);
          masked_memcpy(dst, row, skip, gfx->img.w, width, SCALE_MASK(scale));
        }
        dst += SCREEN_W;
        dy++;
      }
      if (bit == 0x8000) {
        bit = 1;
      } else {
        bit <<= 1;
      }
    }
  }
}


/* 317e:0bf2 */

/* Draw a plain or hot-spot graphic at (x, y) scaled by `scale`/16, clipped to `rect`. */
void blitGfxRect(stgo_t far *gfx, int x, int y, brect_t far *rect, unsigned char scale,
                 unsigned char mirror)
{
  if (gfx == NULL) {
    return;
  }
  if (!gfx->type) {
    gfx = stshLoadGfx((cte_t far *)gfx);
  }
  if (gfx->type == STG_RLE) {
    if (scale == FULL_SCALE) {
      blitGfx10((stg_t far *)gfx, x, y, rect, mirror);
    } else {
      blitGfxN((stg_t far *)gfx, x, y, rect, scale, mirror);
    }
  } else if (gfx->type != STG_RLE_ORIGIN) {
    printf("error(27) \r");
    biosReadKey();
  } else if (!mirror) {
    if (scale == FULL_SCALE) {
      blitGfx10(&gfx->img, x - gfx->ox, y - gfx->oy, rect, mirror);
    } else {
      blitGfxN(&gfx->img, x - ((scale * gfx->ox) >> 4), y - ((scale * gfx->oy) >> 4), rect,
               scale, mirror);
    }
  } else {
    if (scale == FULL_SCALE) {
      blitGfx10(&gfx->img, x + gfx->ox - (gfx->img.w - 1), y - gfx->oy, rect, mirror);
    } else {
      blitGfxN(&gfx->img, x - ((scale * (gfx->img.w - 1 - gfx->ox)) >> 4),
               y - ((scale * gfx->oy) >> 4), rect, scale, mirror);
    }
  }
}


/* 317e:0db7 */

/* Draw `gfx` every second row from y1 to y2 at column x, its scale going from shade1 to
   shade2 (Bresenham steps). */
void blit_gradientV(stg_t far *gfx, int x, int y1, unsigned char shade1, int y2,
                    unsigned char shade2, brect_t far *rect)
{
  int scale;
  int tmp;
  int half;
  int step;
  int rem;
  int sign;
  int err;
  int y;

  step = 0;
  if (y2 < y1) {
    tmp = y1;
    y1 = y2;
    y2 = tmp;
    tmp = shade1;
    shade1 = shade2;
    shade2 = tmp;
  }
  half = (y2 - y1) >> 1;
  if (half == 0) {
    step = 0;
    rem = 0;
  } else {
    step = (shade2 - shade1) / half;
    rem = abs((shade2 - shade1) % half);
  }
  sign = ovc07_signum(shade2 - shade1);
  err = abs(half) >> 1;
  y = y1;
  scale = shade1;
  for (y = y1; y <= y2; y += 2) {
    blitGfxN(gfx, x, y, rect, scale, 0);
    scale += step;
    err += rem;
    if (abs(half) <= err) {
      err -= abs(half);
      scale += sign;
    }
  }
}


/* 317e:0ebe */

/* Plot the decoded row `src` (`srcLen` pixels, columns picked by `mask`, the first `skip`
   picked ones dropped) one pixel per column from (x, y) along a slope: y moves by `step` per
   column plus `sign` whenever the remainder `rem` accumulates past `dx`.  Colour 0 and rows
   outside clipTop..clipBottom are skipped; at most `width` columns are drawn. */
void blit_compute1(unsigned dstSeg, int y, int x, unsigned char far *src, unsigned skip,
                   unsigned srcLen, unsigned width, unsigned mask, int dx, int step, int rem,
                   int sign, int clipTop, int clipBottom)
{
  unsigned char far *dst;
  unsigned i;
  unsigned col;
  unsigned drawn;
  register int err;
  register int row;
  register unsigned bit;

  err = dx >> 1;
  row = y;
  bit = 1;
  dst = SCREEN_PTR(dstSeg, x);
  col = 0;
  drawn = 0;
  i = 0;
  while (i < srcLen) {
    if (mask & bit) {
      if (col >= skip) {
        if (src[i] != 0 && row >= clipTop && row <= clipBottom) {
          dst[row * SCREEN_W] = src[i];
        }
        dst++;
        drawn++;
        if (drawn >= width) {
          return;
        }
      }
      col++;
      err += rem;
      row += step;
      if (err >= dx) {
        row += sign;
        err -= dx;
      }
    }
    if (bit == 0x8000) {
      bit = 1;
    } else {
      bit <<= 1;
    }
    i++;
  }
}


/* 317e:0f7d */

/* Draw `gfx` along the line (x1, y1)-(x2, y2), every column sheared to follow it, at the scale
   of the larger shade; clipped to `rect`. */
void blit_gradientLine(stg_t far *gfx, int x1, int y1, unsigned char shade1, int x2, int y2,
                       unsigned char shade2, brect_t far *rect, unsigned char mirror)
{
  rowdecoder_t decode;
  unsigned char scale;
  int tmp;
  int skip;
  unsigned i;
  int width;
  int left;
  int rx1;
  int ry1;
  int rx2;
  int ry2;
  int step;
  int rem;
  int sign;
  int dx;
  int dy;
  unsigned char far *src;
  unsigned char row[ROW_BUF];
  unsigned bit;
  int y;

  if (x1 > x2) {
    tmp = x1;
    x1 = x2;
    x2 = tmp;
    tmp = y1;
    y1 = y2;
    y2 = tmp;
    tmp = shade1;
    shade1 = shade2;
    shade2 = tmp;
  }
  if (gfx == NULL) {
    return;
  }
  if (!shade1) {
    return;
  }
  if (!gfx->type) {
    gfx = stshLoadGfx((cte_t far *)gfx);
  }
  if (gfx->type != STG_RLE) {
    stExit(0x1A);
  }
  rx1 = rect->x;
  ry1 = rect->y;
  rx2 = rect->w;
  ry2 = rect->h;
  if (x1 >= rx1) {
    left = x1;
    skip = 0;
  } else {
    left = rx1;
    skip = rx1 - x1;
  }
  if (rx2 < x2) {
    width = rx2 - left + 1;
  } else {
    width = x2 - left + 1;
  }
  if (width <= 0) {
    return;
  }
  scale = shade1 > shade2 ? shade1 : shade2;
  y1 -= (scale * gfx->h) >> 4;
  y2 -= (scale * gfx->h) >> 4;
  bit = 1;
  if (!mirror) {
    decode = unrle;
  } else {
    decode = unrle_mirror;
  }
  src = gfx->data;
  dx = x2 - x1;
  dy = y2 - y1;
  if (dx == 0) {
    step = 0;
    rem = 0;
  } else {
    step = dy / dx;
    rem = abs(dy % dx);
  }
  sign = ovc07_signum(dy);
  for (y = y1, i = 0; i < gfx->h && y <= ry2; i++) {
    src += decode(src, row, gfx->w);
    if (SCALE_MASK(scale) & bit) {
      blit_compute1(rect->seg, y, left, row, skip, gfx->w, width, SCALE_MASK(scale), dx, step,
                    rem, sign, ry1, ry2);
      y++;
    }
    if (bit == 0x8000) {
      bit = 1;
    } else {
      bit <<= 1;
    }
  }
}


/* 317e:11f0 */

/* Fill GfxRndBytes with 256 random bytes, seeded from (GfxRndSeed, GfxRndSeed2). */
void gfxInitRand(void)
{
  int i;

  srand8((long)(int)GfxRndSeed2 + (int)(GfxRndSeed << 8));
  for (i = 0; i < 256; i++) {
    GfxRndBytes[i] = randBelow(256);
  }
}


/* 317e:1240 */

/* Draw a band of graphics every 4 rows along the line (x1, y1)-(x2, y2) (lifted by the shade),
   the scale going from shade1 to shade2: `gfxA` where the random byte's low 3 bits are below
   `level`, else `gfxB`.  The line itself is drawn first in colour 0x35. */
void blit_gradientBand(stg_t far *gfxA, stg_t far *gfxB, int x1, int y1, unsigned char shade1,
                       int x2, int y2, unsigned char shade2, brect_t far *rect,
                       unsigned char level)
{
  unsigned rnd;
  int y;
  int scale;
  int tmp;
  int scaleStep;
  int scaleRem;
  int scaleSign;
  int scaleErr;
  int xStep;
  int xRem;
  int xSign;
  int xErr;
  int yStep;
  int n;

  yStep = 4;
  y1 += (shade1 * 0x38) >> 4;
  y2 += (shade2 * 0x38) >> 4;
  ovc07_clipAndDrawLine(x1, y1, x2, y2, 0x35, rect);
  scaleStep = 0;
  if (y2 < y1) {
    tmp = x1;
    x1 = x2;
    x2 = tmp;
    tmp = y1;
    y1 = y2;
    y2 = tmp;
    tmp = shade1;
    shade1 = shade2;
    shade2 = tmp;
  }
  n = (y2 - y1) / yStep;
  if (n == 0) {
    scaleStep = 0;
    scaleRem = 0;
  } else {
    scaleStep = (shade2 - shade1) / n;
    scaleRem = abs((shade2 - shade1) % n);
  }
  scaleSign = ovc07_signum(shade2 - shade1);
  scaleErr = n >> 1;
  if (n == 0) {
    xStep = 0;
    xRem = 0;
  } else {
    xStep = (x2 - x1) / n;
    xRem = abs((x2 - x1) % n);
  }
  xSign = ovc07_signum(x2 - x1);
  xErr = n >> 1;
  y = y1;
  scale = shade1;
  rnd = x1 << 2;
  for (y = y1; y <= y2; y += yStep) {
    rnd &= 0xFF;
    if ((GfxRndBytes[rnd++] & 7) < level) {
      blitGfxN(gfxA, x1 - 7, y - 2, rect, scale, 0);
    } else {
      blitGfxN(gfxB, x1 - 7, y - 2, rect, scale, 0);
    }
    scale += scaleStep;
    scaleErr += scaleRem;
    if (scaleErr >= n) {
      scaleErr -= n;
      scale += scaleSign;
    }
    x1 += xStep;
    xErr += xRem;
    if (xErr >= n) {
      xErr -= n;
      x1 += xSign;
    }
  }
}
