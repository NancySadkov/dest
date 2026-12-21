/* Prototypes of ovc29_anim. */
#ifndef P29_H
#define P29_H
void animInitSeqs(void);
void animAdvance(int16_t slot, unsigned char seq, int16_t x, int16_t y, brect_t far *dst);
#endif
