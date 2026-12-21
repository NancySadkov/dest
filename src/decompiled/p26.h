/* Prototypes of ovc26_fillgrid. */
#ifndef P26_H
#define P26_H
void ovc26_floodFill(int16_t x, int16_t y, uint8_t ignoreBlocked);
bool ovc26_planPath(int16_t entityIndex);
bool ovc26_buildPathStep(int16_t entityIndex, uint8_t far *moved, uint8_t far *dirtyRows);
#endif
