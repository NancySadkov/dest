/*
 * rtc.c - the compiler's own helper routines, recovered from the original's CRT segment.
 *
 * Turbo C emits calls to these for long arithmetic and far-pointer operations; Ghidra spells
 * `LXMUL@` as `LXMUL_at_` and models each long result through a hidden pointer.  Only four of
 * them are actually named by the recovered game code - LXMUL@, LXLSH@, LXRSH@ and PADD@ - so the
 * rest of the block (LDIV@/LUDIV@/LMOD@/LXURSH@/F_SCOPY/__fstrncpy and the N_* normalisation
 * helpers) was dead weight and has been dropped; the Turbo C library supplies its own copies
 * whenever a module needs them.
 *
 * The recovered bodies used to read the entry registers directly (AX / CX / CL / DX), i.e. they
 * returned whatever happened to be in a register, because Ghidra modelled the helpers' register
 * interface as unconnected locals.  Each helper is now a plain C function that computes the value
 * its name promises.
 * the value its name promises.
 */
#include "recovered.h"


void __cdecl16far ___exit_dummy(void)

{
  return;
}



/* LXMUL@ - 32 x 32 -> 32 multiply.
   The call sites pass the long result through a hidden pointer, so both the store and the
   returned pointer are kept. */

int32_t * __cdecl16far LXMUL_at_(int32_t *retStorage,int32_t a,int32_t b)

{
  *retStorage = a * b;
  return retStorage;
}



/* LXLSH@ - long shift left by CL.  The original only defines the result for counts below 16 in
   the first step and 16..31 in the second; C's shift operator covers both cases identically. */

int32_t * __cdecl16far LXLSH_at_(int32_t *retStorage,int32_t i,byte s)

{
  *retStorage = (int32_t)((uint32_t)i << (s & 0x1f));
  return retStorage;
}



/* LXRSH@ - signed long shift right by CL (arithmetic shift, sign preserved). */

int32_t * __cdecl16far LXRSH_at_(int32_t *retStorage,int32_t n,uint8_t cx)

{
  *retStorage = n >> (cx & 0x1f);
  return retStorage;
}



/* PADD@ - add a 32-bit delta to a far pointer and normalise the result.

   The compiler's helper takes DX:AX as the far pointer and CX:BX as the delta.  Ghidra modelled
   both as far_t values, so the delta arrives packed in the second argument with its `seg` half
   holding the high word and its `ofs` half the low word.  The result is normalised the way every
   other far-pointer routine here does it: the offset is reduced to 0..15 and the difference is
   carried into the segment. */

far_t PADD_at_(far_t padBase,far_t padOfs)

{
  uint32_t lin;
  far_t result;

  lin = ((uint32_t)padBase.seg << 4) + padBase.ofs;
  lin = lin + (((uint32_t)padOfs.seg << 16) | padOfs.ofs);
  result.seg = (uint16_t)(lin >> 4);
  result.ofs = (uint16_t)(lin & 0xf);
  return result;
}
