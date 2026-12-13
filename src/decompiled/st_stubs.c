/* GUESS: stubs for the symbols the recovery could not resolve.
 *
 * Each one is listed in scripts/model/unresolved.tsv with the reason.  They
 * return 0 (or are zero-initialised), so the image links and can be run; they
 * are placeholders, not recovered code. */
#include "recovered.h"

/* GUESS: target address is data or a fragment in the original */
int func_0x00010264()
{
  return 0;
}

/* GUESS: target address is data or a fragment in the original */
int func_0x00010268()
{
  return 0;
}

/* GUESS: target address is data or a fragment in the original */
int func_0x000318f5()
{
  return 0;
}

/* GUESS: target address is data or a fragment in the original */
int func_0x0004f29c()
{
  return 0;
}

/* GUESS: target address is data or a fragment in the original */
int func_0x0004f32d()
{
  return 0;
}

/* GUESS: target address is data or a fragment in the original */
int func_0x0004f68f()
{
  return 0;
}

/* GUESS: target address is data or a fragment in the original */
int func_0x0004f735()
{
  return 0;
}

/* GUESS: target address is data or a fragment in the original */
int func_0x0004f930()
{
  return 0;
}

/* GUESS: target address is data or a fragment in the original */
int func_0x0004fcda()
{
  return 0;
}

/* GUESS: target address is data or a fragment in the original */
int func_0x0007164e()
{
  return 0;
}

/* Original: `push cs; call 0` inside the overlay - a far call to offset 0 of the
   module segment, i.e. stshAllocStub, whose result comes back in DX:AX as a
   far pointer (segment high, offset low). */
uint32_t func_0x0007ffe0(uint16_t seg)
{
  void far *p = stshAllocStub();

  return ((uint32_t)FP_SEG(p) << 16) | (uint32_t)FP_OFF(p);
}
/* GUESS: body not recovered */
int EXT_FUN_8000_f2fa()
{
  return 0;
}

/* GUESS: body not recovered */
int halt_baddata()
{
  return 0;
}



/* Ghidra renders an inline `INT n` as `pc = swi(n); (*pc)();`.

   Verified against the original: the interrupt is executed *here*, inside swi(),
   and the pointer returned only has to be callable - so every `(*pc)()` is a
   no-op but the DOS call has already happened.  What remains unrecovered is the
   *register interface*: call sites read the register outputs as though the
   interrupt returned them, which Ghidra modelled as
   unattached variables.  Recovering those means rewriting each call site with
   explicit inline asm (as was done for ioErrorHndlrInstall/Uninstall).  It is a
   FAR function: taking its address with a near cast baked the link-time segment
   in as an immediate (absolute memory once DOS loads). */

/* The returned pointer only has to be callable; it must be FAR so the compiler
   emits a normal relocation instead of a near cast that bakes in the link-time
   segment. */
static void far st_swi_target(void)
{
}

code *swi(int vector)
{
  if (vector == 0x1a) {
    asm int 1ah;
  }
  else {
    asm int 21h;
  }
  return (code *)st_swi_target;
}

/* GUESS: Borland floating-point runtime data */
int _emu = 0;

/* GUESS: Borland floating-point runtime data */
int _fperror = 0;


/* VROOMM initialisers.  The overlay link takes the real implementations from OVERLAY.LIB
   (`__OvrInitEms`/`__OvrInitExt`); TLINK matches external names case-insensitively, so these
   uppercase stand-ins shadow them and VROOMM never initialises.  Define USING_OVERLAY when
   building the overlay link to leave the library's versions in place. */
#ifndef USING_OVERLAY
int _OVRINITEMS(void)
{
  return 0;
}

int _OVRINITEXT(void)
{
  return 0;
}
#endif

/* stshStoreFile returns a far pointer in DX:AX.  The recovered call sites used a
   prototype without a return type, so DX was lost and the .seg field was filled
   with the dead link-time data-segment constant (doc/segment_195d.md).
   This wrapper performs the same call and hands both halves back. */
/* stshStoreFile returns a far pointer in DX:AX.  The image calls it with one far pointer
   (`les bx,ptr [bp-4]; push es:[bx+0x302]; push es:[bx+0x300]; lcall 0x188,0x25; add sp,4`), so the
   wrapper takes and returns a far_t. */
far_t stsh_store(void far *data)
{
  far_t result;
  uint16_t ofs;
  uint16_t s;

  asm {
    push word ptr [(data) + 2];
    push word ptr [(data)];
    call far ptr ovr_stshStoreFile;
    add sp,4;
    mov ofs,ax;
    mov s,dx;
  }
  result.ofs = ofs;
  result.seg = s;
  return result;
}