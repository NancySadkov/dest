/* Prototypes of ovc07_gfxutil. */
#ifndef P07_H
#define P07_H
void ovc07_swapWords(uint16_t far *wordA, uint16_t far *wordB);
int ovc07_signum(int value);
void ovc07_fillTriangle(int x1, int y1, int x2, int y2, int x3, int y3, int colour,
                        brect_t far *clip);
void ovc07_clipFillRect(int x1, int y1, int x2, int y2, int colour, brect_t far *clip);
void ovc07_clipAndDrawLine(int x1, int y1, int x2, int y2, uint8_t colour, brect_t far *clip);
#endif
