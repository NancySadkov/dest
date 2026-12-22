/* Prototypes of anim. */
#ifndef ANIM_H
#define ANIM_H
void animInitSeqs(void);
void animAdvance(int16_t slot, unsigned char seq, int16_t x, int16_t y, brect_t far *dst);
#endif
