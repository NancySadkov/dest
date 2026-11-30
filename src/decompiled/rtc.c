/*
 * rtc.c - the compiler's own helper routines, recovered from the original's CRT segment.
 *
 * Turbo C emits calls to these for long arithmetic and far-pointer/struct operations; Ghidra
 * spells `LDIV@` as `LDIV_at_`.  They are runtime, not game code, so they sit beside crtl.c in
 * the set the toolchain supplies.  They exist here only so the game modules' call sites keep
 * linking; a later pass replaces those call sites with plain C arithmetic and deletes this file.
 */
#include "recovered.h"




/* Compiler-generated helper symbols (Turbo C emits these for long arithmetic and
   far-pointer/struct operations; Ghidra spells `LDIV@` as `LDIV_at_`).  Kept here so the
   recovered CRT can be dropped; a later pass inlines them as plain C arithmetic. */


void __cdecl16far ___exit_dummy(void)

{
  return;
}




long * __cdecl16far LXMUL_at_(long *retStorage,long a,long b)

{
  int in_AX;
  int in_BX;
  
  return (long *)(in_AX * in_BX);
}




void __cdecl16far F_SCOPY(far_t src,far_t dst,uint16_t n)

{
  uint16_t *puVar1;
  uint16_t *puVar2;
  uint uVar3;
  uint16_t *puVar4;
  uint16_t *puVar5;
  
  puVar4 = (uint16_t *)src.ofs;
  puVar5 = (uint16_t *)dst.ofs;
  for (uVar3 = n >> 1; uVar3 != 0; uVar3 = uVar3 - 1) {
    puVar2 = puVar5;
    puVar5 = puVar5 + 1;
    puVar1 = puVar4;
    puVar4 = puVar4 + 1;
    *puVar2 = *puVar1;
  }
  for (uVar3 = (uint)((n & 1) != 0); uVar3 != 0; uVar3 = uVar3 - 1) {
    puVar2 = puVar5;
    puVar5 = (uint16_t *)((int)puVar5 + 1);
    puVar1 = puVar4;
    puVar4 = (uint16_t *)((int)puVar4 + 1);
    *(undefined1 *)puVar2 = *(undefined1 *)puVar1;
  }
  return;
}




int N_LDIV_at_(uint dividendLo,uint dividendHi,uint divisorLo)

{
  ulong uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  bool bVar5;
  bool bVar6;
  uint in_stack_00000008;
  
  if ((in_stack_00000008 == 0) && ((dividendHi == 0 || (divisorLo == 0)))) {
    dividendLo = (uint)(CONCAT22(dividendHi,dividendLo) / (ulong)divisorLo);
  }
  else {
    bVar6 = (int)dividendHi < 0;
    if (bVar6) {
      bVar5 = dividendLo != 0;
      dividendLo = -dividendLo;
      dividendHi = -(uint)bVar5 - dividendHi;
    }
    if ((int)in_stack_00000008 < 0) {
      bVar5 = divisorLo != 0;
      divisorLo = -divisorLo;
      in_stack_00000008 = -(uint)bVar5 - in_stack_00000008;
      bVar6 = !bVar6;
    }
    iVar2 = 0x20;
    uVar4 = 0;
    uVar3 = 0;
    do {
      bVar5 = (int)dividendLo < 0;
      dividendLo = dividendLo * 2;
      uVar1 = (ulong)CONCAT12(bVar5,dividendHi) << 1;
      dividendHi = (uint)uVar1 | (uint)bVar5;
      bVar5 = (uVar1 & 0x10000) != 0;
      uVar1 = (ulong)CONCAT12(bVar5,uVar3) << 1;
      uVar3 = (uint)uVar1 | (uint)bVar5;
      uVar4 = uVar4 << 1 | (uint)((uVar1 & 0x10000) != 0);
      if ((in_stack_00000008 <= uVar4) && ((in_stack_00000008 < uVar4 || (divisorLo <= uVar3)))) {
        bVar5 = uVar3 < divisorLo;
        uVar3 = uVar3 - divisorLo;
        uVar4 = (uVar4 - in_stack_00000008) - (uint)bVar5;
        dividendLo = dividendLo + 1;
      }
      iVar2 = iVar2 + -1;
    } while (iVar2 != 0);
    if (bVar6) {
      dividendLo = -dividendLo;
    }
  }
  return dividendLo;
}




long __stdcall16far LDIV_at_(long a,long b)

{
  ulong uVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  bool bVar7;
  bool bVar8;
  
  if (((*(uint16_t *)((uint8_t *)&(b) + 2)) == 0) && (((*(uint16_t *)((uint8_t *)&(a) + 2)) == 0 || ((int)b == 0)))) {
    iVar2 = (int)((ulong)a / (b & 0xffffU));
    iVar4 = 0;
  }
  else {
    bVar8 = a < 0;
    if (bVar8) {
      a = CONCAT22(-(uint)((int)a != 0) - (*(uint16_t *)((uint8_t *)&(a) + 2)),-(int)a);
    }
    if (b < 0) {
      b = CONCAT22(-(uint)((int)b != 0) - (*(uint16_t *)((uint8_t *)&(b) + 2)),-(int)b);
      bVar8 = !bVar8;
    }
    iVar3 = 0x20;
    uVar6 = 0;
    uVar5 = 0;
    do {
      iVar4 = (int)a;
      iVar2 = iVar4 * 2;
      uVar1 = (ulong)CONCAT12(iVar4 < 0,(int)((ulong)a >> 0x10)) << 1;
      iVar4 = (int)(uVar1 | iVar4 < 0);
      bVar7 = (uVar1 & 0x10000) != 0;
      uVar1 = (ulong)CONCAT12(bVar7,uVar5) << 1;
      uVar5 = (uint)uVar1 | (uint)bVar7;
      uVar6 = uVar6 << 1 | (uint)((uVar1 & 0x10000) != 0);
      if ((ulong)b <= CONCAT22(uVar6,uVar5)) {
        bVar7 = uVar5 < (uint)b;
        uVar5 = uVar5 - (uint)b;
        uVar6 = (uVar6 - (int)((ulong)b >> 0x10)) - (uint)bVar7;
        iVar2 = iVar2 + 1;
      }
      a = CONCAT22(iVar4,iVar2);
      iVar3 = iVar3 + -1;
    } while (iVar3 != 0);
    if (bVar8) {
      bVar8 = iVar2 != 0;
      iVar2 = -iVar2;
      iVar4 = -(uint)bVar8 - iVar4;
    }
  }
  return CONCAT22(iVar4,iVar2);
}




int N_LUDIV_at_(uint dividendLo,uint dividendHi,uint divisorLo)

{
  ulong uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  bool bVar5;
  uint in_stack_00000008;
  
  if ((in_stack_00000008 == 0) && ((dividendHi == 0 || (divisorLo == 0)))) {
    dividendLo = (uint)(CONCAT22(dividendHi,dividendLo) / (ulong)divisorLo);
  }
  else {
    iVar2 = 0x20;
    uVar4 = 0;
    uVar3 = 0;
    do {
      bVar5 = (int)dividendLo < 0;
      dividendLo = dividendLo * 2;
      uVar1 = (ulong)CONCAT12(bVar5,dividendHi) << 1;
      dividendHi = (uint)uVar1 | (uint)bVar5;
      bVar5 = (uVar1 & 0x10000) != 0;
      uVar1 = (ulong)CONCAT12(bVar5,uVar3) << 1;
      uVar3 = (uint)uVar1 | (uint)bVar5;
      uVar4 = uVar4 << 1 | (uint)((uVar1 & 0x10000) != 0);
      if ((in_stack_00000008 <= uVar4) && ((in_stack_00000008 < uVar4 || (divisorLo <= uVar3)))) {
        bVar5 = uVar3 < divisorLo;
        uVar3 = uVar3 - divisorLo;
        uVar4 = (uVar4 - in_stack_00000008) - (uint)bVar5;
        dividendLo = dividendLo + 1;
      }
      iVar2 = iVar2 + -1;
    } while (iVar2 != 0);
  }
  return dividendLo;
}




uint32_t __stdcall16far LUDIV_at_(int dividendLo,uint dividendHi,uint divisorLo,uint divisorHi)

{
  ulong uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  bool bVar5;
  
  if ((divisorHi == 0) && ((dividendHi == 0 || (divisorLo == 0)))) {
    dividendLo = (int)(CONCAT22(dividendHi,dividendLo) / (ulong)divisorLo);
    dividendHi = 0;
  }
  else {
    iVar2 = 0x20;
    uVar4 = 0;
    uVar3 = 0;
    do {
      bVar5 = dividendLo < 0;
      dividendLo = dividendLo * 2;
      uVar1 = (ulong)CONCAT12(bVar5,dividendHi) << 1;
      dividendHi = (uint)uVar1 | (uint)bVar5;
      bVar5 = (uVar1 & 0x10000) != 0;
      uVar1 = (ulong)CONCAT12(bVar5,uVar3) << 1;
      uVar3 = (uint)uVar1 | (uint)bVar5;
      uVar4 = uVar4 << 1 | (uint)((uVar1 & 0x10000) != 0);
      if ((divisorHi <= uVar4) && ((divisorHi < uVar4 || (divisorLo <= uVar3)))) {
        bVar5 = uVar3 < divisorLo;
        uVar3 = uVar3 - divisorLo;
        uVar4 = (uVar4 - divisorHi) - (uint)bVar5;
        dividendLo = dividendLo + 1;
      }
      iVar2 = iVar2 + -1;
    } while (iVar2 != 0);
  }
  return CONCAT22(dividendHi,dividendLo);
}




uint N_LMOD_at_(uint dividendLo,uint dividendHi,uint divisorLo)

{
  ulong uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  bool bVar6;
  uint in_stack_00000008;
  
  uVar4 = 2;
  if ((in_stack_00000008 == 0) && ((dividendHi == 0 || (divisorLo == 0)))) {
    dividendLo = (uint)(CONCAT22(dividendHi,dividendLo) % (ulong)divisorLo);
  }
  else {
    if ((int)dividendHi < 0) {
      bVar6 = dividendLo != 0;
      dividendLo = -dividendLo;
      dividendHi = -(uint)bVar6 - dividendHi;
      uVar4 = 0xe;
    }
    if ((int)in_stack_00000008 < 0) {
      bVar6 = divisorLo != 0;
      divisorLo = -divisorLo;
      in_stack_00000008 = -(uint)bVar6 - in_stack_00000008;
      uVar4 = uVar4 ^ 4;
    }
    iVar2 = 0x20;
    uVar5 = 0;
    uVar3 = 0;
    do {
      bVar6 = (int)dividendLo < 0;
      dividendLo = dividendLo * 2;
      uVar1 = (ulong)CONCAT12(bVar6,dividendHi) << 1;
      dividendHi = (uint)uVar1 | (uint)bVar6;
      bVar6 = (uVar1 & 0x10000) != 0;
      uVar1 = (ulong)CONCAT12(bVar6,uVar3) << 1;
      uVar3 = (uint)uVar1 | (uint)bVar6;
      uVar5 = uVar5 << 1 | (uint)((uVar1 & 0x10000) != 0);
      if ((in_stack_00000008 <= uVar5) && ((in_stack_00000008 < uVar5 || (divisorLo <= uVar3)))) {
        bVar6 = uVar3 < divisorLo;
        uVar3 = uVar3 - divisorLo;
        uVar5 = (uVar5 - in_stack_00000008) - (uint)bVar6;
        dividendLo = dividendLo + 1;
      }
      iVar2 = iVar2 + -1;
    } while (iVar2 != 0);
    if ((uVar4 & 2) != 0) {
      uVar4 = uVar4 >> 1;
      dividendLo = uVar3;
    }
    if ((uVar4 & 4) != 0) {
      dividendLo = -dividendLo;
    }
  }
  return dividendLo;
}




long __stdcall16far LMOD_at_(long dividend,long divisor)

{
  ulong uVar1;
  uint uVar2;
  int iVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  bool bVar9;
  int iVar3;
  
  uVar7 = 2;
  if (((*(uint16_t *)((uint8_t *)&(divisor) + 2)) == 0) && (((*(uint16_t *)((uint8_t *)&(dividend) + 2)) == 0 || ((int)divisor == 0)))) {
    uVar2 = (uint)((ulong)dividend % (divisor & 0xffffU));
    uVar5 = 0;
  }
  else {
    if (dividend < 0) {
      dividend = CONCAT22(-(uint)((int)dividend != 0) - (*(uint16_t *)((uint8_t *)&(dividend) + 2)),-(int)dividend);
      uVar7 = 0xe;
    }
    if (divisor < 0) {
      divisor = CONCAT22(-(uint)((int)divisor != 0) - (*(uint16_t *)((uint8_t *)&(divisor) + 2)),-(int)divisor);
      uVar7 = uVar7 ^ 4;
    }
    iVar4 = 0x20;
    uVar8 = 0;
    uVar6 = 0;
    do {
      iVar3 = (int)dividend;
      uVar2 = iVar3 * 2;
      uVar1 = (ulong)CONCAT12(iVar3 < 0,(int)((ulong)dividend >> 0x10)) << 1;
      uVar5 = (uint)(uVar1 | iVar3 < 0);
      bVar9 = (uVar1 & 0x10000) != 0;
      uVar1 = (ulong)CONCAT12(bVar9,uVar6) << 1;
      uVar6 = (uint)uVar1 | (uint)bVar9;
      uVar8 = uVar8 << 1 | (uint)((uVar1 & 0x10000) != 0);
      if ((ulong)divisor <= CONCAT22(uVar8,uVar6)) {
        bVar9 = uVar6 < (uint)divisor;
        uVar6 = uVar6 - (uint)divisor;
        uVar8 = (uVar8 - (int)((ulong)divisor >> 0x10)) - (uint)bVar9;
        uVar2 = uVar2 + 1;
      }
      dividend = CONCAT22(uVar5,uVar2);
      iVar4 = iVar4 + -1;
    } while (iVar4 != 0);
    if ((uVar7 & 2) != 0) {
      uVar7 = uVar7 >> 1;
      uVar2 = uVar6;
      uVar5 = uVar8;
    }
    if ((uVar7 & 4) != 0) {
      bVar9 = uVar2 != 0;
      uVar2 = -uVar2;
      uVar5 = -(uint)bVar9 - uVar5;
    }
  }
  return CONCAT22(uVar5,uVar2);
}




int N_LXLSH_at_(void)

{
  int in_AX;
  byte in_CL;
  
  if (in_CL < 0x10) {
    return in_AX << (in_CL & 0x1f);
  }
  return 0;
}




long * __cdecl16far LXLSH_at_(long *retStorage,long i,byte s)

{
  int in_AX;
  byte in_CL;
  
  if (in_CL < 0x10) {
    return (long *)(in_AX << (in_CL & 0x1f));
  }
  return (long *)0x0;
}




uint N_LXRSH_at_(void)

{
  uint in_AX;
  byte in_CL;
  int in_DX;
  
  if (in_CL < 0x10) {
    return in_AX >> (in_CL & 0x1f) | in_DX << (0x10 - in_CL & 0x1f);
  }
  return in_DX >> (in_CL - 0x10 & 0x1f);
}




long * __cdecl16far LXRSH_at_(long *retStorage,long n,uint8_t cx)

{
  uint in_AX;
  byte in_CL;
  int in_DX;
  
  if (in_CL < 0x10) {
    return (long *)(in_AX >> (in_CL & 0x1f) | in_DX << (0x10 - in_CL & 0x1f));
  }
  return (long *)(in_DX >> (in_CL - 0x10 & 0x1f));
}




uint N_LXURSH_at_(void)

{
  uint in_AX;
  byte in_CL;
  uint in_DX;
  
  if (in_CL < 0x10) {
    return in_AX >> (in_CL & 0x1f) | in_DX << (0x10 - in_CL & 0x1f);
  }
  return in_DX >> (in_CL - 0x10 & 0x1f);
}




uint32_t * __cdecl16far LXURSH_at_(uint32_t *retStorage,uint32_t val,uint8_t sh)

{
  uint in_AX;
  byte in_CL;
  uint in_DX;
  
  if (in_CL < 0x10) {
    return (uint32_t *)(in_AX >> (in_CL & 0x1f) | in_DX << (0x10 - in_CL & 0x1f));
  }
  return (uint32_t *)(in_DX >> (in_CL - 0x10 & 0x1f));
}




uint N_PADD_at_(void)

{
  char in_AL;
  byte bVar1;
  undefined1 extraout_AH;
  int in_CX;
  char in_BL;
  
  if (in_CX < 0) {
    bVar1 = sub1_at__at_();
    return CONCAT11(extraout_AH,bVar1);
  }
  return (byte)(in_AL + in_BL) & 0xf;
}




far_t PADD_at_(far_t padBase,far_t padOfs)

{
  uint in_AX;
  int in_CX;
  uint16_t in_DX;
  uint in_BX;
  far_t fVar1;
  undefined1 extraout_AH;
  
  if (in_CX < 0) {
    (*(uint8_t *)((uint8_t *)&(fVar1.ofs))) = sub1_at__at_();
    (*(uint8_t *)((uint8_t *)&(fVar1.ofs) + 1)) = extraout_AH;
    fVar1.seg = in_DX;
    return fVar1;
  }
  if (CARRY2(in_AX,in_BX)) {
    in_DX = in_DX + 0x1000;
  }
  return far_from_u32((uint32_t)(CONCAT22(CONCAT11((char)(in_DX >> 8) + (char)in_CX * '\x10',(char)in_DX) +
                          (in_AX + in_BX >> 4),in_AX + in_BX) & 0xffff000f));
}




uint32_t __cdecl16near N_LXMUL_at_(void)

{
  uint in_AX;
  int iVar1;
  int in_CX;
  int in_DX;
  uint in_BX;
  
  iVar1 = 0;
  if (in_DX != 0) {
    iVar1 = in_DX * in_BX;
  }
  if (in_CX != 0) {
    iVar1 = in_CX * in_AX + iVar1;
  }
  return CONCAT22((int)((ulong)in_AX * (ulong)in_BX >> 0x10) + iVar1,
                  (int)((ulong)in_AX * (ulong)in_BX));
}




char * __cdecl16far __fstrncpy(char *dst,char *src,uint16_t n)

{
  char *pcVar1;
  char *pcVar2;
  uint16_t uVar3;
  int iVar4;
  char *pcVar5;
  char *pcVar6;
  uint16_t uVar7;
  uint16_t uVar8;
  
  uVar7 = (uint16_t)((ulong)src >> 0x10);
  pcVar5 = (char *)src;
  uVar3 = n;
  pcVar6 = pcVar5;
  do {
    if (uVar3 == 0) break;
    uVar3 = uVar3 - 1;
    pcVar1 = pcVar6;
    pcVar6 = pcVar6 + 1;
  } while (*pcVar1 != '\0');
  uVar8 = (uint16_t)((ulong)dst >> 0x10);
  pcVar6 = (char *)dst;
  for (iVar4 = n - uVar3; iVar4 != 0; iVar4 = iVar4 + -1) {
    pcVar2 = pcVar6;
    pcVar6 = pcVar6 + 1;
    pcVar1 = pcVar5;
    pcVar5 = pcVar5 + 1;
    *pcVar2 = *pcVar1;
  }
  for (; uVar3 != 0; uVar3 = uVar3 - 1) {
    pcVar1 = pcVar6;
    pcVar6 = pcVar6 + 1;
    *pcVar1 = '\0';
  }
  return (char *)dst;
}




byte __cdecl16far sub1_at__at_(void)

{
  char in_AL;
  char in_BL;
  
  return in_AL - in_BL & 0xf;
}
