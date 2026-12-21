/* Prototypes of ovc01_driver (implemented in assembly: ovc01asm.asm).
   Screen buffers are 320x200 bytes addressed by segment only (offset = y * 320 + x). */
#ifndef P01_H
#define P01_H
void far *mkp(void far *p);
void __cdecl16far biosVideoCall(uint16_t ax);
uint16_t biosReadKey(void);
char __cdecl16far biosKeyAvail(void);
uint16_t __cdecl16far miceButtonsStates(void);
void __cdecl16far blitRaw(uint16_t x1,uint16_t y1,uint16_t x2,uint16_t y2,uint16_t srcSeg,uint16_t dstSeg);
void __cdecl16far lbm_combine_bitplanes(far_t src,far_t dst,uint16_t npixels,uint16_t nplanes,uint16_t plane_sz);
uint32_t __cdecl16far swapBytes32(uint32_t be);
uint16_t __cdecl16far swapBytes16(uint16_t w);
char __cdecl16far driver_terrainShadeSloped(char cornerA,byte cornerB,char cornerC);
char __cdecl16far driver_terrainShadeFlat(char cornerA,byte cornerB,char cornerC);
void __cdecl16far miceDisableHandler(void);
uint16_t __cdecl16far miceButton0PressStates(void);
void __cdecl16far miceSetPosition(uint16_t col,uint16_t row);
void __cdecl16far vgaSetPalette(uint8_t far *pal,uint8_t first,uint16_t count);
void __cdecl16far vgaSetPalette8bit(uint8_t far *pal);
int16_t __cdecl16far unrle(unsigned char far *src, unsigned char far *dst, uint16_t len);
int16_t __cdecl16far rle_blit_decode(byte far *src, byte far *dst, uint16_t sz);
void __cdecl16far grabRemap(far_t pixels,uint8_t scolor,uint8_t dcolor);
void __cdecl16far masked_memcpy(char far *dst,char far *src,int16_t skip,int16_t src_sz,int16_t dst_sz,uint16_t mask);
int16_t __cdecl16far countRunLength(char far *src, uint16_t avail, uint16_t maxRun);
int16_t __cdecl16far rle_line(uint8_t far *src, uint8_t far *dst, uint16_t npixels);
int16_t __cdecl16far unrle_mirror(unsigned char far *src, unsigned char far *dst, uint16_t len);
int16_t __cdecl16far unrle_mirrorTransparent(char far *src, char far *dst, uint16_t count);
void __cdecl16far driver_ditherRun(unsigned char far *buf, uint16_t count, unsigned char fill, unsigned char threshold, unsigned char far *pattern, uint16_t index);
void __cdecl16far driver_drawLine(int16_t x1,int16_t y1,int16_t x2,int16_t y2,int16_t colour,uint16_t dstSeg);
void __cdecl16far driver_hLine(uint16_t x1,uint16_t x2,uint16_t y,uint8_t colour,uint16_t dstSeg);
void __cdecl16far driver_fillRect(uint16_t x1,uint16_t y1,uint16_t x2,uint16_t y2,int16_t colour,uint16_t dstSeg);
void __cdecl16far driver_cornerPattern(int16_t ofs,byte y,uint8_t colour1,uint8_t colour2,uint16_t dstSeg);
void __cdecl16far driver_cornerPatternMirrored(int16_t ofs,byte y,uint8_t colour1,uint8_t colour2,uint16_t dstSeg);
/* Audio Interface Library calls through INT 66h */
unsigned char __cdecl16far digSoundPlaying(void);
int16_t __cdecl16far digPlayPreformatedSound(void far *sound);
int16_t __cdecl16far digPlayPreformatedData(void far *sound);
void __cdecl16far digStopCurrentSound(void);
int16_t __cdecl16far digPreformatSound(void far *sound);
char __cdecl16far digIsInstalled(void);
int16_t __cdecl16far midPlaySequence(int16_t sequence);
int16_t __cdecl16far midSegueSequence(int16_t sequence,int16_t marker);
int16_t __cdecl16far midRegisterXMIDI(void far *xmidi,uint16_t size,int16_t sequence);
void __cdecl16far midMidiStop(void);
int16_t __cdecl16far midGetSequenceStatus(void);
int16_t __cdecl16far midIsLoaded(void);
int16_t __cdecl16far midLoadDriver(void far *state,void far *driver);
int16_t __cdecl16far digSetSterioPanning(int16_t pan);
int16_t __cdecl16far midSetRelativeValue(int16_t value,int16_t time);
void __cdecl16far driver_fillTriangle(int16_t x1,int16_t y1,int16_t x2,int16_t y2,int16_t x3,int16_t y3,int16_t colour,uint16_t dstSeg);
void __cdecl16far driver_fillSpan(int16_t x1,int16_t x2,int16_t y,int16_t colour,brect_t far *clip);
uint8_t __cdecl16far vda_query(void);
void __cdecl16far driver_setMapFlagsRect(uint32_t buf,int16_t x1,int16_t y1,int16_t x2,int16_t y2,uint16_t mask);
void __cdecl16far driver_clearMapFlagsRect(uint32_t buf,int16_t x1,int16_t y1,int16_t x2,int16_t y2,uint16_t mask);
void __cdecl16far driver_unrleScreen(void far *src, void far *dst, int16_t lines);
void __cdecl16far driver_unrleSprite(void far *src, void far *dst);
void __cdecl16far vgaDoSomethingWithPalette(int16_t far *paletteData);
void __cdecl16far vgaWaitVerticalRetrace(void);
void far * __cdecl16far lowNibble(void far *p);
void __cdecl16far driver_copyWords(void far *src, void far *dst, uint16_t count);
void __cdecl16far driver_zeroWords(void far *dst, uint16_t count);
void __cdecl16far fli_readColorChunk(void far *src, void far *dst);
#endif
