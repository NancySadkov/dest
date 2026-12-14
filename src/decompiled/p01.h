/* Prototypes of ovc01_driver (implemented in assembly: ovc01asm.asm).
   Screen buffers are 320x200 bytes addressed by segment only (offset = y * 320 + x). */
#ifndef P01_H
#define P01_H
void far *mkp(void far *p);
void __cdecl16far biosVideoCall(uint16_t ax);
unsigned biosReadKey(void);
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
int __cdecl16far unrle(unsigned char far *src, unsigned char far *dst, unsigned len);
int __cdecl16far rle_blit_decode(byte far *src, byte far *dst, uint16_t sz);
void __cdecl16far grabRemap(far_t pixels,uint8_t scolor,uint8_t dcolor);
void __cdecl16far masked_memcpy(char far *dst,char far *src,int skip,int src_sz,int dst_sz,uint mask);
int16_t __cdecl16far countRunLength(char far *src, uint16_t avail, uint16_t maxRun);
int __cdecl16far rle_line(uint8_t far *src, uint8_t far *dst, uint16_t npixels);
int __cdecl16far unrle_mirror(unsigned char far *src, unsigned char far *dst, unsigned len);
int16_t __cdecl16far unrle_mirrorTransparent(char far *src, char far *dst, uint16_t count);
void __cdecl16far driver_ditherRun(unsigned char far *buf, unsigned count, unsigned char fill, unsigned char threshold, unsigned char far *pattern, unsigned index);
void __cdecl16far driver_drawLine(int x1,int y1,int x2,int y2,int colour,uint16_t dstSeg);
void __cdecl16far driver_hLine(uint x1,uint x2,uint16_t y,uint8_t colour,uint16_t dstSeg);
void __cdecl16far driver_fillRect(uint x1,uint y1,uint x2,uint y2,int colour,uint16_t dstSeg);
void __cdecl16far driver_cornerPattern(int ofs,byte y,uint8_t colour1,uint8_t colour2,uint16_t dstSeg);
void __cdecl16far driver_cornerPatternMirrored(int ofs,byte y,uint8_t colour1,uint8_t colour2,uint16_t dstSeg);
/* Audio Interface Library calls through INT 66h */
unsigned char __cdecl16far digSoundPlaying(void);
int __cdecl16far digPlayPreformatedSound(void far *sound);
int __cdecl16far digPlayPreformatedData(void far *sound);
void __cdecl16far digStopCurrentSound(void);
int __cdecl16far digPreformatSound(void far *sound);
char __cdecl16far digIsInstalled(void);
int __cdecl16far midPlaySequence(int sequence);
int __cdecl16far midSegueSequence(int sequence,int marker);
int __cdecl16far midRegisterXMIDI(void far *xmidi,uint16_t size,int sequence);
void __cdecl16far midMidiStop(void);
int __cdecl16far midGetSequenceStatus(void);
int __cdecl16far midIsLoaded(void);
int __cdecl16far midLoadDriver(void far *state,void far *driver);
int __cdecl16far digSetSterioPanning(int pan);
int __cdecl16far midSetRelativeValue(int value,int time);
void __cdecl16far driver_fillTriangle(int x1,int y1,int x2,int y2,int x3,int y3,int colour,uint16_t dstSeg);
void __cdecl16far driver_fillSpan(int x1,int x2,int y,int colour,brect_t far *clip);
uint8_t __cdecl16far vda_query(void);
void __cdecl16far driver_setMapFlagsRect(uint32_t buf,int x1,int y1,int x2,int y2,uint mask);
void __cdecl16far driver_clearMapFlagsRect(uint32_t buf,int x1,int y1,int x2,int y2,uint mask);
void __cdecl16far driver_unrleScreen(void far *src, void far *dst, int lines);
void __cdecl16far driver_unrleSprite(void far *src, void far *dst);
void __cdecl16far vgaDoSomethingWithPalette(int far *paletteData);
void __cdecl16far vgaWaitVerticalRetrace(void);
void far * __cdecl16far lowNibble(void far *p);
void __cdecl16far driver_copyWords(void far *src, void far *dst, uint16_t count);
void __cdecl16far driver_zeroWords(void far *dst, uint16_t count);
void __cdecl16far fli_readColorChunk(void far *src, void far *dst);
#endif
