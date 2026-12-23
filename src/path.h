/* Prototypes of path. */
#ifndef PATH_H
#define PATH_H
void path_floodFill(int16_t x, int16_t y, uint8_t ignoreBlocked);
bool path_planPath(int16_t entityIndex);
bool path_buildPathStep(int16_t entityIndex, uint8_t far *moved, uint8_t far *dirtyRows);
#endif
