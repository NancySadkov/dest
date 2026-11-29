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
  long *plVar1;
  uint16_t numHi;           /* the LDIV numerator's high word, always 0 */
  uint16_t argLo;           /* argWord's low word, left in SI */
  int termC;                /* the third weighted term, clamped 0..200 */
  uint mulArg;              /* the multiplier the image leaves in DI */
  uint result;              /* the weighted average this returns */
  long lVar5;
  long lVar6;
  long *plVar7;
  uint16_t divHi;           /* the divisor's high word, always 0 */
  uint16_t longLo;
  uint32_t argWord;         /* the caller's 32-bit argument */
  int dividendHi;
  
  lVar6 = CONCAT22((int)((ulong)argWord >> 0x10),argLo);
  if ((GLeaderSheets[partyIndex])->population == 0) {
    result = (uint)(partyIndex >> 6) << 8;
  }
  else {
    divHi = 0;
    plVar7 = (long *)(GLeaderSheets[partyIndex])->population;
    numHi = 0;
    plVar1 = LXMUL_at_(plVar7,(ulong)mulArg << 0x10,lVar6);
    lVar5 = ((long)((long)CONCAT22(numHi,plVar1)) / (long)((long)CONCAT22(divHi,plVar7)));
    result = (uint)lVar5;
    if (200 < result) {
      result = 200;
    }
    divHi = 0;
    plVar7 = (long *)(GLeaderSheets[partyIndex])->population;
    numHi = 0;
    plVar1 = LXMUL_at_(plVar7,(ulong)mulArg << 0x10,lVar6);
    longLo = (uint16_t)lVar6;
    lVar6 = ((long)((long)CONCAT22(numHi,plVar1)) / (long)((long)CONCAT22(divHi,plVar7)));
    lVar5 = CONCAT22((uint)lVar6,longLo);
    if (200 < (uint)lVar6) {
      lVar5 = CONCAT22(200,longLo);
    }
    divHi = 0;
    plVar7 = (long *)(GLeaderSheets[partyIndex])->population;
    numHi = 0;
    plVar1 = LXMUL_at_(plVar7,(ulong)mulArg << 0x10,lVar5);
    dividendHi = (int)((ulong)lVar5 >> 0x10);
    lVar6 = ((long)((long)CONCAT22(numHi,plVar1)) / (long)((long)CONCAT22(divHi,plVar7)));
    termC = (int)lVar6;
    if (termC < 0) {
      termC = 0;
    }
    if (200 < termC) {
      termC = 200;
    }
    result = (result + dividendHi + termC) / 6;
  }
  return result;
}


