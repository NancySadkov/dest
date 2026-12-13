/* Prototypes of ovc26_fillgrid. */
#ifndef P26_H
#define P26_H
void __cdecl16far ovc26_floodFill(int x,int y,uint8_t ignoreBlocked);
bool __cdecl16far ovc26_nearestCursorCell(int entityIndex);
bool __cdecl16far ovc26_randomStepToDest(int entityIndex,uint8_t far *moved,uint8_t far *dirtyRows);
#endif
