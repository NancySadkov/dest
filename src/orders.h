/* Prototypes of orders. */
#ifndef ORDERS_H
#define ORDERS_H
int16_t unit_sightRadius(int16_t unit);
void unit_markVisibility(void);
unsigned char keyprocessor_handleCursorKeys(int16_t far *x, int16_t far *y, unsigned char far *order);
void unit_defineRegionCommand(unsigned char slot);
void unit_setSquareTriangle(unsigned char slot, int16_t x, int16_t y);
void unit_setEntityOrders(unsigned char order, int16_t index, unsigned char far *dirtyRows);
#endif
