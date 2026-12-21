/* Prototypes of ovc07_gfxutil. */
#ifndef P07_H
#define P07_H
void ovc07_swapWords(uint16_t far *wordA, uint16_t far *wordB);
int16_t ovc07_signum(int16_t value);
void ovc07_fillTriangle(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t x3, int16_t y3, int16_t colour,
                        brect_t far *clip);
void ovc07_clipFillRect(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t colour, brect_t far *clip);
void ovc07_clipAndDrawLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t colour, brect_t far *clip);
#endif
