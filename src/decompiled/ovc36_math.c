/*
 * ovc36_math.c - recovered from STRONG.EXE
 * memory block: OVC36_math.c
 * range: 67d1:0000 - 67d1:015f
 * functions: 1
 */
#include "recovered.h"


/* 67d1:0000 */

/* [R4] calls LDIV_at_ */

uint __cdecl16far ovc36_weightedRating(byte partyIndex)

{
  /* Recovered from 67d1:0000.  Every term is clamp(100 * field / population, 0..200) and the
     result is their sum divided by 6 (0125: ax = di + [bp-2] + si ; bx = 6 ; div bx).

     The three fields are read at fixed offsets from the leader sheet, so they are spelled as byte
     offsets rather than invented member names; `population` (the divisor at +0x4d) is the struct's
     own field. */
  uint population;
  uint termA;
  uint termB;
  uint termC;

  population = (uint)(GLeaderSheets[partyIndex])->population;
  if (population == 0) {
    return 0;                       /* 001c: cmp word [bx+0x4d],0 ; 0023: mov al,0 */
  }
  termA = (uint)((100L * *(uint16_t *)((char *)(GLeaderSheets[partyIndex]) + 0x4f))
                 / (long)population);
  if (200 < termA) {
    termA = 200;
  }
  termB = (uint)((100L * *(uint16_t *)((char *)(GLeaderSheets[partyIndex]) + 0x5b))
                 / (long)population);
  if (200 < termB) {
    termB = 200;
  }
  /* this term is signed: 00fa cdq sign-extends the +0x54 word before the multiply */
  termC = (uint)((long)(int)*(int16_t *)((char *)(GLeaderSheets[partyIndex]) + 0x54) * 100
                 / (long)(int)population);
  if ((int)termC < 0) {
    termC = 0;
  }
  if (200 < (int)termC) {
    termC = 200;
  }
  return (termA + termB + termC) / 6;
}


