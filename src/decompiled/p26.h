/* Prototypes of ovc26_fillgrid. */
#ifndef P26_H
#define P26_H
void ovc26_floodFill(int x, int y, uint8_t ignoreBlocked);
bool ovc26_planPath(int entityIndex);
bool ovc26_buildPathStep(int entityIndex, uint8_t far *moved, uint8_t far *dirtyRows);
#endif
