/* Prototypes of ovc06_blit. */
#ifndef P06_H
#define P06_H
void far *stshRleSub(unsigned char far *src, uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey,
                     uint16_t hdrsz);
stg_t far *stshRleCut(unsigned char far *src, uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey);
stgo_t far *stshRleCutHotspot(unsigned char far *src, uint16_t sx, uint16_t sy, uint16_t ex,
                         uint16_t ey, int16_t ox, int16_t oy);
void blitLoadRleGfx(stg_t far *gfx, unsigned char far *dst);
void drawGfx(stg_t far *gfx, unsigned char far *dst, unsigned char transparent);
void blitGfx10(stg_t far *gfx, int16_t x, int16_t y, brect_t far *rect, unsigned char mirror);
void blit_clipBlitGfx(stg_t far *gfx, int16_t x, int16_t y, brect_t far *rect);
void blitGfxN(stg_t far *gfx, int16_t x, int16_t y, brect_t far *rect, unsigned char scale,
              unsigned char mirror);
void blit_ditherFill(unsigned char far *buf, uint16_t count, unsigned char value,
                     unsigned char chance);
void copyGrayscalePalette(unsigned char far *buf, int16_t count);
void gfxRlePrepare(stgo_t far *gfx, int16_t x, int16_t y, brect_t far *rect, unsigned char scale,
                   unsigned char mirror, unsigned char fill, unsigned char threshold,
                   unsigned char index);
void blitGfxRect(stgo_t far *gfx, int16_t x, int16_t y, brect_t far *rect, unsigned char scale,
                 unsigned char mirror);
void blit_gradientV(stg_t far *gfx, int16_t x, int16_t y1, unsigned char shade1, int16_t y2,
                    unsigned char shade2, brect_t far *rect);
void blit_plotRowSloped(uint16_t dstSeg, int16_t y, int16_t x, unsigned char far *src, uint16_t skip,
                   uint16_t srcLen, uint16_t width, uint16_t mask, int16_t dx, int16_t step, int16_t rem,
                   int16_t sign, int16_t clipTop, int16_t clipBottom);
void blit_gradientLine(stg_t far *gfx, int16_t x1, int16_t y1, unsigned char shade1, int16_t x2, int16_t y2,
                       unsigned char shade2, brect_t far *rect, unsigned char mirror);
void gfxInitRand(void);
void blit_gradientBand(stg_t far *gfxA, stg_t far *gfxB, int16_t x1, int16_t y1, unsigned char shade1,
                       int16_t x2, int16_t y2, unsigned char shade2, brect_t far *rect,
                       unsigned char level);
#endif
