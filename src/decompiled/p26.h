/* Prototypes of ovc26_fillgrid. */
#ifndef P26_H
#define P26_H
void __cdecl16far ovc26_floodFill(int x,int y,uint8_t ignoreBlocked);
uint __cdecl16far ovc26_nearestCursorCell(int entityIndex);
uint __cdecl16far ovc26_randomStepToDest(int entityIndex,uint16_t outFlag,uint16_t outFlagSeg,uint16_t flagsOfs,uint16_t flagsSeg);
#endif
