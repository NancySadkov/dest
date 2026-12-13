/* Prototypes of ovc06_blit. */
#ifndef P06_H
#define P06_H
far_t * __cdecl16far stshRleSub(far_t *__return_storage_ptr__,uint8_t *src,uint16_t sx,uint16_t sy,uint16_t ex,uint16_t ey,int16_t hdrsz);
far_t * __cdecl16far stshRleCut(far_t *__return_storage_ptr__,far_t src,int16_t sx,int16_t sy,int16_t ex,int16_t ey,uint16_t arg7,uint16_t arg8,uint16_t arg9);
far_t * __cdecl16far stshRleType2(far_t *__return_storage_ptr__,far_t pixels,int16_t sx,int16_t sy,int16_t ex,int16_t ey,int16_t ox,int16_t oy,uint16_t arg9,uint16_t arg10);
void __cdecl16far blitLoadRleGfx(far_t gfx,far_t dst,uint16_t arg3);
void __cdecl16far drawGfx(far_t gfx,far_t dst,bool type);
void __cdecl16far blitGfx10(far_t gfx,uint16_t x,uint16_t y,brect_t *dst,bool type,uint16_t arg6,uint16_t arg7);
void __cdecl16far blit_clipBlitGfx(far_t gfx, int x, int y, brect_t far *rect);
void __cdecl16far blitGfxN(far_t gfx,int16_t x,int16_t y,brect_t *dst,uint8_t type,bool mirror);
void __cdecl16far blit_ditherFill(byte far *buf, uint16_t count, byte value, byte chance);
void __cdecl16far copyGrayscalePalette(uint8_t *dst,int count);
void __cdecl16far gfxRlePrepare(far_t gfx,int x,int y,int *rectOfs,char scale,char flip,uint16_t arg7,uint16_t arg8,uint16_t arg9,uint16_t arg10,uint16_t arg11,uint16_t arg12,uint16_t arg13);
void __cdecl16far blitGfxRect(far_t gfx,int16_t x,int16_t y,brect_t *dst,uint8_t type,bool mirror,uint16_t arg7,uint16_t arg8,uint16_t arg9,uint16_t arg10,uint16_t arg11,uint16_t arg12);
void __cdecl16far blit_gradientV(far_t gfx,int16_t x,int y,byte shade1,int y2,byte shade2,brect_t *rect,uint16_t type,uint16_t arg9,uint16_t arg10,uint16_t arg11,uint16_t arg12,uint16_t arg13,uint16_t arg14,uint16_t arg15);
void __cdecl16far blit_compute1(uint16_t dstSeg,int16_t y,int16_t x,far_t src,uint16_t imgWidth,uint16_t clipWidth,uint16_t mask,uint16_t dx,int16_t ySlope,int16_t yRemainder,int16_t yStep,int16_t yJump,int16_t clipTop,int16_t clipBottom);
void __cdecl16far blit_gradientLine(far_t gfx,int x1,int y1,byte shade1,int x2,int y2,byte shade2,int *rectOfs,uint16_t arg9,uint16_t arg10,uint16_t arg11,uint16_t arg12,uint16_t arg13,uint16_t arg14,uint16_t arg15);
void __cdecl16far gfxInitRand(void);
void __cdecl16far blit_gradientBand(far_t gfx,far_t gfx_00,int x1,int y1,byte shade1,int x2,int y2,byte shade2,brect_t *rect,uint16_t type,byte highlightLevel,uint16_t arg12,uint16_t arg13,uint16_t arg14,uint16_t arg15,uint16_t arg16,uint16_t arg17);
#endif
