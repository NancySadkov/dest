/* Prototypes of shapes. */
#ifndef SHAPES_H
#define SHAPES_H
void shapes_swapWords(uint16_t far *wordA, uint16_t far *wordB);
int16_t shapes_signum(int16_t value);
void shapes_fillTriangle(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t x3, int16_t y3, int16_t colour,
                        brect_t far *clip);
void shapes_clipFillRect(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t colour, brect_t far *clip);
void shapes_clipAndDrawLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t colour, brect_t far *clip);
#endif
