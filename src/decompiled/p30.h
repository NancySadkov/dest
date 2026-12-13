/* Prototypes of ovc30_waves. */
#ifndef P30_H
#define P30_H
uint __cdecl16far ovc30_difficultyFactor(void);
void __cdecl16far ovc30_nextWave(byte flags);
uint16_t __cdecl16far ovc30_randomInBand(byte band);
undefined1 __cdecl16far ovc30_compute1(byte level);
uint __cdecl16far ovc30_createLeader(byte gindex,uint16_t x,uint16_t y);
byte __cdecl16far ovc30_textDivideError(byte gindex,int frames,char mode,byte percent,uint16_t arg5,uint16_t arg6);
void __cdecl16far ovc30_ditherUnitCells(int centerX,int centerY,uint16_t arg3);
#endif
