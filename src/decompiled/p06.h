/* Prototypes of ovc06_blit. */
#ifndef P06_H
#define P06_H
void far *stshRleSub(unsigned char far *src, unsigned sx, unsigned sy, unsigned ex, unsigned ey,
                     unsigned hdrsz);
stg_t far *stshRleCut(unsigned char far *src, unsigned sx, unsigned sy, unsigned ex, unsigned ey);
stgo_t far *stshRleCutHotspot(unsigned char far *src, unsigned sx, unsigned sy, unsigned ex,
                         unsigned ey, int ox, int oy);
void blitLoadRleGfx(stg_t far *gfx, unsigned char far *dst);
void drawGfx(stg_t far *gfx, unsigned char far *dst, unsigned char transparent);
void blitGfx10(stg_t far *gfx, int x, int y, brect_t far *rect, unsigned char mirror);
void blit_clipBlitGfx(stg_t far *gfx, int x, int y, brect_t far *rect);
void blitGfxN(stg_t far *gfx, int x, int y, brect_t far *rect, unsigned char scale,
              unsigned char mirror);
void blit_ditherFill(unsigned char far *buf, unsigned count, unsigned char value,
                     unsigned char chance);
void copyGrayscalePalette(unsigned char far *buf, int count);
void gfxRlePrepare(stgo_t far *gfx, int x, int y, brect_t far *rect, unsigned char scale,
                   unsigned char mirror, unsigned char fill, unsigned char threshold,
                   unsigned char index);
void blitGfxRect(stgo_t far *gfx, int x, int y, brect_t far *rect, unsigned char scale,
                 unsigned char mirror);
void blit_gradientV(stg_t far *gfx, int x, int y1, unsigned char shade1, int y2,
                    unsigned char shade2, brect_t far *rect);
void blit_plotRowSloped(unsigned dstSeg, int y, int x, unsigned char far *src, unsigned skip,
                   unsigned srcLen, unsigned width, unsigned mask, int dx, int step, int rem,
                   int sign, int clipTop, int clipBottom);
void blit_gradientLine(stg_t far *gfx, int x1, int y1, unsigned char shade1, int x2, int y2,
                       unsigned char shade2, brect_t far *rect, unsigned char mirror);
void gfxInitRand(void);
void blit_gradientBand(stg_t far *gfxA, stg_t far *gfxB, int x1, int y1, unsigned char shade1,
                       int x2, int y2, unsigned char shade2, brect_t far *rect,
                       unsigned char level);
#endif
