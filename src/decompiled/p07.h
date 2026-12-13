/* Prototypes of ovc07_gfxutil. */
#ifndef P07_H
#define P07_H
void __cdecl16far ovc07_swapWords(uint16_t far *wordA,uint16_t far *wordB);
uint16_t __cdecl16far ovc07_signum(int value);
void __cdecl16far ovc07_clipFillRect(int x1, int y1, int x2, int y2, uint16_t colour, brect_t far *rect, uint16_t arg7);
void __cdecl16far ovc07_clipAndDrawLine(int ofs1,int row1,int ofs2,int row2,uint8_t colour,brect_t *rect,uint16_t arg7);
#endif
