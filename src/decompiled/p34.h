/* Prototypes of ovc34_unit. */
#ifndef P34_H
#define P34_H
int unit_sightRadius(int unit);
void unit_markVisibility(void);
unsigned char keyprocessor_handleCursorKeys(int far *x, int far *y, unsigned char far *order);
void unit_defineRegionCommand(unsigned char slot);
void unit_setSquareTriangle(unsigned char slot, int x, int y);
void unit_setEntityOrders(unsigned char order, int index, unsigned char far *dirtyRows);
#endif
