/*
 * util.c - game helpers that lived in the original's 1000_TEXT segment.
 *
 * The original links the Turbo C runtime and these routines into one segment, so the
 * recovery grouped them together in crtl.c.  AGENTS.md keeps the runtime with the
 * toolchain, so everything whose behaviour is the game's rather than the compiler's lives
 * here: the audio driver hooks, the XMS/EMS block layer, the stash scan, the 8-bit RNG and
 * the DOS critical-error handler installer.
 */
#include "recovered.h"


bool __cdecl16far audio_init(uint16_t seg)

{
  int iVar1;
  
  audio_init_data.seg = seg - 0x10;
  iVar1 = func_0x00010264(0x1000);
  return iVar1 == 0;
}


void __cdecl16far audio_done(uint16_t seg)

{
  fp_audio_done.seg = seg - 0x10;
  func_0x00010268(0x1000);
  return;
}


/* XMS layer, from the original 1000:02c9 (xms_init) and 1000:032f (xmsFree).

   xms_init:
     02d3 mov ax,4300h / int 2fh          ; XMS installation check, AL=80h when present
     02dc mov ax,4310h / int 2fh          ; driver entry -> ES:BX
     02e1 mov cs:[0x2b1],bx / [0x2b3],es  ; xms_driver
     02eb mov ah,8 / lcall cs:[0x2b1]     ; query free: AX = largest block KB
     02f2 mov cs:[0x2b5],ax
     02fa mov dx,ax / mov ah,9 / lcall    ; allocate DX KB, handle in DX
     0307 mov cs:[0x2b7],dx               ; xms_handle
     030c mov ax,[0x2b5] / cl=10 / shl    ; return DX:AX = KB*1024 (bytes)
     0314 mov dx,[0x2b5] / cl=6 / shr
     0322 xor ax,ax / xor dx,dx           ; failure path also clears [0x2b5]

   The driver entry is kept in DGROUP (`xms_driver`) instead of the original's CS:0x2b1, which is
   the same lifetime because this module is resident. */

static uint16_t xmsFreeKb;      /* the original's cs:[0x2b5] */

uint32_t __cdecl16far xms_init(uint32_t *retStorage)

{
  uint16_t (far *fn)(void);
  uint8_t installed;
  uint16_t handle;
  uint16_t drvOfs;
  uint16_t drvSeg;

  (void)retStorage;
  asm {
    mov ax,0x4300
    int 0x2f
    mov installed,al
  }
  if (installed != 0x80) {
    xmsFreeKb = 0;
    return 0;
  }
  asm {
    mov ax,0x4310
    int 0x2f
    mov drvOfs,bx
    mov drvSeg,es
  }
  xms_driver.ofs = drvOfs;
  xms_driver.seg = drvSeg;
  fn = (uint16_t (far *)(void))MK_FP(xms_driver.seg,xms_driver.ofs);
  asm mov ah,8;
  xmsFreeKb = fn();
  if (xmsFreeKb == 0) {
    xmsFreeKb = 0;
    return 0;
  }
  asm {
    mov dx,xmsFreeKb
    mov ah,9
  }
  handle = fn();
  if (handle == 0) {
    xmsFreeKb = 0;
    return 0;
  }
  xms_handle = handle;
  return (uint32_t)xmsFreeKb << 10;
}


void __cdecl16far xmsFree(void)

{
  uint16_t (far *fn)(void);

  /* 1000:033a: AH=0Ah with DX = the block handle, through the same driver entry */
  if (xms_handle != 0) {
    fn = (uint16_t (far *)(void))MK_FP(xms_driver.seg,xms_driver.ofs);
    asm {
      mov dx,xms_handle
      mov ah,0x0a
    }
    fn();
  }
  return;
}


void __cdecl16far stshInit_scan(uint32_t handle)

{
  ulong uVar1;
  int iVar2;
  
  uVar1 = handle + 0x3ff;
  iVar2 = 10;
  do {
    xms_handle = (uint16_t)(CONCAT12((uVar1 & 0x10000) != 0,(int)uVar1) >> 1);
    uVar1 = CONCAT22((uint)(uVar1 >> 0x11),xms_handle);
    iVar2 = iVar2 + -1;
  } while (iVar2 != 0);
  (*(code *)xms_driver.ofs)(0x1000);
  return;
}


uint32_t __cdecl16far ems_init(uint32_t *retStorage)

{
  /* GUESS: 0 = "no upper memory / no expanded memory".  The recovered body was `swi()` soup
     (it calls the interrupt vector with stale registers, i.e. INT 21h with an arbitrary AH),
     and the real allocation sequence lives in an overlay.  The call site proves the ABI is a
     DX:AX result compared against the largest stash file's size; returning 0 takes the
     documented "no UMB" path, where the stash stays on disk exactly as it does on a machine
     without upper memory. */
  (void)retStorage;
  return 0;
}


int __cdecl16far ems_init2(void)

{
  code *pcVar1;
  char int21Byte;
  int iVar3;
  char extraout_AH;
  uint16_t emsVersionAx;
  char extraout_AH_00;
  char extraout_AH_01;
  uint extraout_DX;
  uint16_t extraout_DX_00;
  undefined1 in_CF;
  bool bVar5;
  int iStack000e;
  int in_stack_00000012;
  
  pcVar1 = (code *)swi(0x21);
  iVar3 = (*pcVar1)();
  if (!(bool)in_CF) {
    pcVar1 = (code *)swi(0x21);
    (*pcVar1)();
    if ((!(bool)in_CF) && (bVar5 = false, (extraout_DX & 0x80) != 0)) {
      pcVar1 = (code *)swi(0x21);
      int21Byte = (*pcVar1)();
      if ((!bVar5) && (bVar5 = false, int21Byte != '\0')) {
        pcVar1 = (code *)swi(0x21);
        (*pcVar1)();
        if (bVar5) {
          return 0;
        }
        pcVar1 = (code *)swi(0x67);
        (*pcVar1)();
        if (extraout_AH != '\0') {
          return 0;
        }
        pcVar1 = (code *)swi(0x67);
        emsVersionAx = (*pcVar1)();
        if ((char)((uint)emsVersionAx >> 8) != '\0') {
          return 0;
        }
        if ((byte)emsVersionAx < 0x40) {
          return 0;
        }
        pcVar1 = (code *)swi(0x67);
        (*pcVar1)();
        if (extraout_AH_00 != '\0') {
          return 0;
        }
        if (iVar3 == 0) {
          return 0;
        }
        pcVar1 = (code *)swi(0x67);
        iStack000e = iVar3;
        (*pcVar1)();
        if (extraout_AH_01 != '\0') {
          return 0;
        }
        iVar3 = 0xe;
        do {
          in_stack_00000012 = in_stack_00000012 << 1;
          iVar3 = iVar3 + -1;
        } while (iVar3 != 0);
        EMS_Handle = extraout_DX_00;
        return in_stack_00000012;
      }
    }
    pcVar1 = (code *)swi(0x21);
    (*pcVar1)();
  }
  return 0;
}


void __cdecl16far emsFree(void)

{
  code *pcVar1;
  
  if (EMS_Handle != 0) {
    pcVar1 = (code *)swi(0x67);
    (*pcVar1)();
    EMS_Handle = 0;
  }
  return;
}


void __cdecl16far ems_realloc(uint32_t handle)

{
  code *pcVar1;
  
  pcVar1 = (code *)swi(0x67);
  (*pcVar1)();
  return;
}


uint8_t __cdecl16far rand8(void)

{
  undefined1 *puVar1;
  undefined1 *puVar2;
  int iVar3;
  uint16_t src;
  uint16_t dst;
  uint32_t dst_c;
  uint32_t src_c;
  
  r8s[0] = r8s[1] + r8s[4] + 1 + r8s[5] + (CARRY1(r8s[1],r8s[4]) || 0xfe < (byte)(r8s[1] + r8s[4]));
  src = 0x6f6;
  dst = 0x6f7;
  for (iVar3 = 5; iVar3 != 0; iVar3 = iVar3 + -1) {
    puVar2 = (undefined1 *)dst;
    dst = dst - 1;
    puVar1 = (undefined1 *)src;
    src = src - 1;
    *puVar2 = *puVar1;
  }
  return r8s[0];
}


void __cdecl16far srand8(uint32_t seed)

{
  uint16_t i;
  
  r8s[1] = (byte)seed ^ 0x55;
  r8s[2] = (*(uint8_t *)((uint8_t *)&(seed) + 1)) ^ 0x55;
  r8s[3] = (*(uint8_t *)((uint8_t *)&(seed) + 2)) ^ 0x55;
  r8s[4] = (*(uint8_t *)((uint8_t *)&(seed) + 3)) ^ 0x55;
  r8s[0] = 0x0;
  r8s[5] = 0x0;
  i = 200;
  do {
    rand8();
    i = i - 1;
  } while (i != 0);
  return;
}











void __cdecl16far
xms_copyFromBlock(int dstLo,uint16_t dstHi,uint srcLo,int srcHi,uint countLo,int countHi)

{
  bool bVar1;
  
  XmsHandle = xms_data2;
  XmsSrcLo = srcLo;
  XmsSrcHi = srcHi;
  XmsPad = 0;
  XmsDstLo = dstLo;
  XmsDstHi = dstHi;
  if ((countLo & 1) != 0) {
    XmsCmdLo = 2;
    XmsCmdHi = 0;
    (*(code *)xms_driver.ofs)(0x1000);
    bVar1 = 0xfffe < XmsSrcLo;
    XmsSrcLo = XmsSrcLo + 1;
    XmsSrcHi = XmsSrcHi + (uint)bVar1;
    XmsDstLo = XmsDstLo + 1;
    bVar1 = countLo == 0;
    countLo = countLo - 1;
    countHi = countHi - (uint)bVar1;
    if ((countHi == 0) && (countLo == 0)) {
      return;
    }
  }
  XmsCmdLo = countLo;
  XmsCmdHi = countHi;
  (*(code *)xms_driver.ofs)(0x1000);
  return;
}


void __cdecl16far
xms_copyToBlock(uint dstLo,int dstHi,int srcLo,uint16_t srcHi,uint countLo,int countHi)

{
  bool bVar1;
  
  XmsHandle = 0;
  XmsSrcLo = srcLo;
  XmsSrcHi = srcHi;
  XmsPad = xms_data2;
  XmsDstLo = dstLo;
  XmsDstHi = dstHi;
  if ((countLo & 1) != 0) {
    XmsCmdLo = 2;
    XmsCmdHi = 0;
    (*(code *)xms_driver.ofs)(0x1000);
    XmsSrcLo = XmsSrcLo + 1;
    bVar1 = 0xfffe < XmsDstLo;
    XmsDstLo = XmsDstLo + 1;
    XmsDstHi = XmsDstHi + (uint)bVar1;
    bVar1 = countLo == 0;
    countLo = countLo - 1;
    countHi = countHi - (uint)bVar1;
  }
  XmsCmdLo = countLo;
  XmsCmdHi = countHi;
  (*(code *)xms_driver.ofs)(0x1000);
  return;
}


void __cdecl16far
ems_memmove1(uint16_t dstOfs,uint16_t dstSeg,uint16_t srcEmsOfs,uint16_t srcEmsOfsHi,uint16_t lenLo,
            uint16_t lenHi)

{
  code *pcVar1;
  
  emms_var05b7 = 1;
  emms_var05b8 = EMS_Handle;
  emms_var05bc = (srcEmsOfsHi << 1 | (uint)((int)srcEmsOfs < 0)) << 1 |
                 (uint)((int)(srcEmsOfs << 1) < 0);
  emms_var05ba = srcEmsOfs & 0x3fff;
  emms_var05be = 0;
  emms_var05bf = 0;
  emms_var05c1 = dstOfs;
  emms_var05c3 = dstSeg;
  emms_var05b3 = lenLo;
  emms_var05b5 = lenHi;
  pcVar1 = (code *)swi(0x67);
  (*pcVar1)();
  return;
}


void __cdecl16far
ems_memmove2(uint16_t dstEmsOfs,uint16_t dstEmsOfsHi,uint16_t srcOfs,uint16_t srcSeg,uint16_t lenLo,
            uint16_t lenHi)

{
  code *pcVar1;
  
  emms_var05b7 = 0;
  emms_var05b8 = 0;
  emms_var05ba = srcOfs;
  emms_var05bc = srcSeg;
  emms_var05be = 1;
  emms_var05bf = EMS_Handle;
  emms_var05c3 = (dstEmsOfsHi << 1 | (uint)((int)dstEmsOfs < 0)) << 1 |
                 (uint)((int)(dstEmsOfs << 1) < 0);
  emms_var05c1 = dstEmsOfs & 0x3fff;
  emms_var05b3 = lenLo;
  emms_var05b5 = lenHi;
  pcVar1 = (code *)swi(0x67);
  (*pcVar1)();
  return;
}


void __cdecl16far ioErrorHndlrInstall(void)

{
  /* 1000:077b..07a6: save the INT 24h vector, hook the handler, retry := 5.  Done in ioerr.asm
     because the handler must be a naked procedure (see the comment there). */
  ioErrInstall();
  return;
}


uint16_t __cdecl16far ioErrorHndlrUninstall(void)

{
  /* 1000:07e6..: restore the saved vector and return the error code the handler recorded. */
  return ioErrUninstall();
}
