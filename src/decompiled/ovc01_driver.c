/*
 * ovc01_driver.c - recovered from STRONG.EXE
 * memory block: OVC01_driver.c
 * range: 2d63:0000 - 2d63:0c1f
 * functions: 60
 */
#include "recovered.h"

extern uint16_t biosReadKeyRaw(void);
extern uint16_t biosKeyAvailRaw(void);


/* 2d63:0000 */

/* packs seg+ofs into a uint32_t */

uint32_t * __cdecl16far mkp(uint32_t *retStorage,uint16_t ofs,uint16_t seg)

{
  /* 2D63:0000, instruction for instruction:

         mov dx, word ptr [bp + 8]     ; seg   (the high half of the far pointer argument)
         mov ax, word ptr [bp + 6]     ; ofs   (the low half)
         mov bx, ax / mov cl, 4 / shr bx, cl
         add dx, bx                    ; seg += ofs >> 4
         and ax, 0xf                   ; ofs &= 0xf
         retf                          ; DX:AX = the normalised far pointer

     The recovered form returned `(uint)retStorage & 0xf`, i.e. AX with DX = 0, so every caller that
     needed the normalised segment received 0.  The ABI view is unusual but exact: the caller pushes
     ofs then seg (two words), and the generated prototype's first parameter is a far pointer, which
     occupies exactly those two words - [bp+6] = ofs and [bp+8] = seg. */
  uint16_t rawOfs = (uint16_t)retStorage;
  uint16_t rawSeg = (uint16_t)((uint32_t)retStorage >> 16);

  return (uint32_t *)MK_FP((uint16_t)(rawSeg + (rawOfs >> 4)),(uint16_t)(rawOfs & 0xf));
}



/* 2d63:0016 */

uint16_t __cdecl16far biosVideoCall(uint8_t operation,uint8_t argument)

{
  /* 2d63:0016: the original saves every register, does `mov ax, word ptr [bp+6]` - i.e. it passes
     the FIRST argument word straight to INT 10h - issues the interrupt and returns the ES the BIOS
     left behind.  The first argument is the video mode, so AH stays 0 (AL = mode): callers use
     0x13 (set mode 13h) and 0x03 (text).  The second parameter is the stray word the recovered
     caller passes and the original never reads.
     The recovered body called the INT 10h *vector* with stale registers, so the mode set never ran
     and whatever function number was in AH executed instead - with `ax` built as op<<8|arg it put
     0x13 in AH, i.e. "write character string" with a wild ES:BP, which is where the rebuild hung. */
  uint16_t axArg;
  uint16_t esArg;

  axArg = (uint16_t)operation;
  (void)argument;
  esArg = 0;
  asm {
    push es;
    push ds;
    push ax;
    push bx;
    push cx;
    push dx;
    push si;
    push di;
    mov  ax,axArg;
    int  10h;
    mov  esArg,es;
    pop  di;
    pop  si;
    pop  dx;
    pop  cx;
    pop  bx;
    pop  ax;
    pop  ds;
    pop  es;
  }
  return esArg;
}



/* 2d63:0030 */

uint16_t __cdecl16far biosReadKey(void)

{
  /* INT 16h AH=00h through the register-level stub: blocks until a key is available
     and returns it in AX.  (Reading 0040:001A/001C directly was tried here and made
     the run stop earlier, so the stub stays.) */
  return biosReadKeyRaw();
}





/* 2d63:0039 */

uint16_t __cdecl16far biosKeyAvail(void)

{
  /* INT 16h AH=01h reports a key when the BIOS ring buffer's head differs from its
     tail.  Reading the two pointers directly is the same test and does not depend on
     the register-level stub: measured at init_base's drain point the buffer was empty
     (40:1A == 40:1C == 0x30) while the thunked call never reported "no key". */
  return *(uint16_t far *)MK_FP(0x40,0x1a) != *(uint16_t far *)MK_FP(0x40,0x1c);
}




/* 2d63:004a */

uint16_t __cdecl16far miceButtonsStates(void)

{
  code *int33Ptr;       /* the INT 33h handler swi() returns */
  uint bxVal;             /* the value the image carries in BX */
  
  int33Ptr = (code *)swi(0x33);
  (*int33Ptr)();
  return bxVal & 7;
}



/* 2d63:005d */

void __cdecl16far
blitRaw(uint16_t x1,uint16_t y1,uint16_t x2,uint16_t y2,uint16_t srcSeg,uint16_t dstSeg)

{
  undefined1 *srcPtr;      /* the source byte for this pixel */
  uint lineOfs;            /* y + y/4, the row's byte offset */
  uint16_t dy;
  uint16_t col;            /* columns left in the current row */
  uint16_t dx;
  uint16_t s;
  uint16_t d;
  uint32_t ps;
  
  lineOfs = CONCAT11((char)y1,(char)(y1 >> 8));
  s = lineOfs + (lineOfs >> 2) + x1;
  dy = (y2 - y1) + 1;
  dx = (x2 - x1) + 1;
  col = dx;
  d = s;
  do {
    for (; col != 0; col = col - 1) {
      srcPtr = (undefined1 *)s;
      s = s + 1;
      *(undefined1 *)d = *srcPtr;
      d = (uint16_t)(d + 1);
    }
    s = s + (0x140 - dx);
    d = d + (0x140 - dx);
    dy = dy - 1;
    col = dx;
  } while (dy != 0);
  return;
}



/* 2d63:00aa */

void __cdecl16far
lbm_combine_bitplanes(far_t src,far_t dst,uint16_t npixels,uint8_t nplanes,uint16_t plane_sz,uint16_t arg6)

{
  byte *pxPtr;              /* the destination pixel */
  uint8_t pixel;
  uint8_t bits;
  uint8_t mask;
  uint16_t s;
  uint16_t ps;
  uint16_t d;
  uint8_t bit0;
  uint32_t pd;
  
  s = src.ofs;
  d = dst.ofs;
  mask = 0x80;
  do {
    pixel = 0x0;
    bits = 0x1;
    ps = s;
    do {
      if ((*(byte *)ps & mask) != 0) {
        pixel = pixel | bits;
      }
      bits = bits << 1 | (char)bits < '\0';
      ps = ps + plane_sz;
    } while (bits != (byte)('\x01' << (nplanes & 7) | 1U >> 8 - (nplanes & 7)));
    pxPtr = (byte *)d;
    d = d + 1;
    *pxPtr = pixel;
    bit0 = mask & 1;
    mask = mask >> 1 | mask << 7;
    if ((bool)bit0) {
      s = s + 1;
    }
    npixels = npixels - 1;
  } while (npixels != 0);
  return;
}



/* 2d63:00eb */

/* Loads big-endian 32bit integer into DX_AX pair
   NOTE: the function has a bug (high order bytes are swapped) */

uint32_t * __cdecl16far be4(uint32_t *retStorage,uint32_t be)

{
  return (uint32_t *)CONCAT11((undefined1)be,(*(uint8_t *)((uint8_t *)&(be) + 1)));
}



/* 2d63:00fc */

/* Flips bytes in a 16bt word */

uint16_t __cdecl16far be2(uint16_t w)

{
  return CONCAT11((undefined1)w,(*(uint8_t *)((uint8_t *)&(w) + 1)));
}



/* 2d63:0107 */

/* [R7] body shape: compute */

char __cdecl16far driver_compute1(char cornerA,byte cornerB,char cornerC)

{
  byte majorTerm;          /* clamped to 2 */
  byte minorTerm;          /* clamped to 0..4 */
  
  majorTerm = (byte)(CONCAT11(CARRY1(cornerC + cornerA,cornerB),cornerC + cornerA + cornerB) >> 7);
  if (2 < majorTerm) {
    majorTerm = 2;
  }
  minorTerm = ((char)(cornerB - cornerA) >> 2) + 2;
  if ((char)minorTerm < '\0') {
    minorTerm = 0;
  }
  else if (4 < minorTerm) {
    minorTerm = 4;
  }
  return (majorTerm * '\x05' + -0xc) - minorTerm;
}



/* 2d63:014b */

/* [R7] body shape: compute */

char __cdecl16far driver_compute2(char cornerA,byte cornerB,char cornerC)

{
  byte sumHi;               /* the summed corners shifted right by seven */
  
  sumHi = (byte)(CONCAT11(CARRY1(cornerC + cornerA,cornerB),cornerC + cornerA + cornerB) >> 7);
  if (2 < sumHi) {
    sumHi = 2;
  }
  return sumHi * '\x05' + -0xe;
}



/* 2d63:017a */

void __cdecl16far miceDisableHandler(void)

{
  code *int33Ptr;       /* the INT 33h handler swi() returns */
  
  int33Ptr = (code *)swi(0x33);
  (*int33Ptr)();
  return;
}



/* 2d63:0190 */

uint16_t __cdecl16far miceButton0PressStates(void)

{
  code *int33Ptr;           /* the INT 33h handler swi() returns */
  uint maskRes;             /* the button mask the handler reports */
  
  int33Ptr = (code *)swi(0x33);
  maskRes = (*int33Ptr)(0x2410);
  return maskRes & 7;
}



/* 2d63:01a7 */

void __cdecl16far miceSetPosition(uint16_t col,uint16_t row)

{
  code *int33Ptr;       /* the INT 33h handler swi() returns */
  
  int33Ptr = (code *)swi(0x33);
  (*int33Ptr)(0x2410);
  return;
}



/* 2d63:01bf */

uint8_t __cdecl16far vgaSetPalette(uint8_t *paletteOfs,uint8_t paletteSeg,int startIndex,uint16_t arg4)

{
  uint8_t *bluePtr;         /* paletteOfs + 2, the blue component */
  undefined1 palHighByte;   /* high byte of the split palette pointer */
  int entries;             /* entries sent to the DAC */
  
  paletteOfs = CONCAT13(palHighByte,CONCAT12(paletteSeg,paletteOfs));
  out(0x3c8,(undefined1)startIndex);
  do {
    out(0x3c9,*paletteOfs);
    bluePtr = paletteOfs + 2;
    out(0x3c9,paletteOfs[1]);
    paletteOfs = paletteOfs + 3;
    out(0x3c9,*bluePtr);
    entries = entries + -1;
  } while (entries != 0);
  return *bluePtr;
}



/* 2d63:01df */

uint8_t __cdecl16far vgaSetPalette8bit(uint8_t far *pal, uint16_t arg2)

{
  uint8_t *bluePtr;         /* pal + 2, the blue component */
  int entries;             /* 0x100 entries sent to the DAC */
  
  out(0x3c8,0);
  entries = 0x100;
  do {
    out(0x3c9,*pal);
    bluePtr = pal + 2;
    out(0x3c9,pal[1]);
    pal = pal + 3;
    out(0x3c9,*bluePtr);
    entries = entries + -1;
  } while (entries != 0);
  return *bluePtr;
}



/* 2d63:0203 */

/* PCX-style RLE decoder.  A control byte below 0x80 is a literal run of ctrl+1 bytes; 0x80 is a
   no-op; anything above is a repeat of the next byte, ~ctrl+2 times.  The loop stops as soon as the
   destination reaches dst+len, and the return value is the number of source bytes consumed (the
   image subtracts only the source offset, so the low word of the far difference). */
uint16_t __cdecl16far unrle(far_t src,far_t dst,uint16_t len)

{
  uint8_t far *s;
  uint8_t far *d;
  uint8_t far *end;
  uint8_t ctrl;
  uint16_t count;
  uint16_t i;

  s = (uint8_t far *)MK_FP(src.seg,src.ofs);
  d = (uint8_t far *)MK_FP(dst.seg,dst.ofs);
  end = (uint8_t far *)MK_FP(dst.seg,dst.ofs + len);
  for (;;) {
    ctrl = *s++;
    if (ctrl == 0x80) {
      continue;
    }
    if (ctrl < 0x80) {
      count = (uint16_t)ctrl + 1;
      for (i = 0; i < count; i++) {
        *d++ = *s++;
      }
    }
    else {
      count = (uint16_t)(uint8_t)(~ctrl) + 2;
      ctrl = *s++;
      for (i = 0; i < count; i++) {
        *d++ = ctrl;
      }
    }
    if (end <= d) {
      break;
    }
  }
  return (uint16_t)(s - (uint8_t far *)MK_FP(src.seg,src.ofs));
}



/* 2d63:0241 */
int __cdecl16far rle_blit_decode(byte far *src, byte far *dst, uint16_t sz)

{
  char *srcByte;
  byte ctrl;
  char runVal;
  byte *srcCursor;
  uint litCount;
  uint16_t i;
  uint16_t end;
  uint16_t ps;
  uint16_t s;
  
  end = sz + (int)dst;
  srcCursor = src;
  do {
    do {
      ps = (uint16_t)srcCursor;
      s = ps + 1;
      ctrl = *(byte *)ps;
      srcCursor = (byte *)(char *)s;
    } while (ctrl == 0x80);
    if (ctrl < 0x80) {
      litCount = (uint)(byte)(ctrl + 1);
      do {
        srcByte = (char *)s;
        s = s + 1;
        if (*srcByte != '\0') {
          *(byte *)(*(uint16_t *)((uint8_t *)&(dst) + 2))   /* hand fix: the segment half is used as an address; make the indirection legal */ = *srcByte;
        }
        (*(uint16_t *)((uint8_t *)&(dst) + 2)) = (*(uint16_t *)((uint8_t *)&(dst) + 2)) + 1;
        litCount = litCount - 1;
      } while (litCount != 0);
    }
    else {
      i = (uint16_t)(byte)((ctrl ^ 0xff) + 2);
      srcByte = (char *)s;
      s = ps + 2;
      runVal = *srcByte;
      if (runVal == '\0') {
        (*(uint16_t *)((uint8_t *)&(dst) + 2)) = (*(uint16_t *)((uint8_t *)&(dst) + 2)) + i;
      }
      else {
        for (; i != 0; i = i - 1) {
          srcByte = (*(uint16_t *)((uint8_t *)&(dst) + 2));
          (*(uint16_t *)((uint8_t *)&(dst) + 2)) = (*(uint16_t *)((uint8_t *)&(dst) + 2)) + 1;
          *srcByte = runVal;
        }
      }
    }
    srcCursor = (byte *)s;
  } while ((*(uint16_t *)((uint8_t *)&(dst) + 2)) < end);
  return s - (int)src;
}


/* 2d63:0292 */

void __cdecl16far grabRemap(far_t pixels,uint8_t scolor,uint8_t dcolor)

{
  uint16_t count;
  uint8_t far *p;

  p = (uint8_t far *)MK_FP(pixels.seg,pixels.ofs);
  count = 64000;
  do {
    if (*p == scolor) {
      *p = dcolor;
    }
    p = p + 1;
    count = count - 1;
  } while (count != 0);
  return;
}



/* 2d63:02b5 */
void __cdecl16far masked_memcpy(char *dst,char *src,int skip,int src_sz,int dst_sz,uint mask,uint16_t arg7)

{
  uint16_t edst;
  uint16_t erc;
  uint arg12;
  
  erc = dst_sz + (int)(*(uint16_t *)((uint8_t *)&(src) + 2));
  edst = mask + (int)dst;
  for (; (dst < edst && ((*(uint16_t *)((uint8_t *)&(src) + 2)) < erc)); (*(uint16_t *)((uint8_t *)&(src) + 2)) = (*(uint16_t *)((uint8_t *)&(src) + 2)) + 1) {
    if ((arg12 & 1) != 0) {
      if (src_sz == 0) {
        if (*(byte *)(*(uint16_t *)((uint8_t *)&(src) + 2))   /* hand fix */ != '\0') {
          *dst = *(byte *)(*(uint16_t *)((uint8_t *)&(src) + 2))   /* hand fix */;
        }
        dst = dst + 1;
      }
      else {
        src_sz = src_sz + -1;
      }
    }
    arg12 = arg12 >> 1 | (uint)((arg12 & 1) != 0) << 0xf;
  }
  return;
}


/* 2d63:02fe */

/* counts the run of bytes equal to the first, bounded by the limit argument */

int16_t __cdecl16far countRunLength(char far *src, uint16_t avail, uint16_t maxRun)

{
  char *runStart;
  char *scan;
  
  if (maxRun < avail) {
    avail = maxRun;
  }
  runStart = (char *)src;
  scan = runStart;
  do {
    scan = scan + 1;
    if (runStart + avail <= scan) break;
  } while (*src == *scan);
  return (int)scan - (int)runStart;
}



/* 2d63:032d */

/* WARNING: Restarted to delay deadcode elimination for space: stack */

int __cdecl16far rle_line(uint8_t far *src, uint8_t far *dst, uint16_t npixels)

{
  uint8_t *curByte;
  uint8_t *outBytePtr;
  uint runLen;
  int litLen;
  uint16_t end;
  uint16_t pps;
  uint16_t c;
  uint16_t ps;
  uint16_t pd;
  
  end = npixels + (int)src;
  ps = (uint16_t)src;
  pd = (uint16_t)(*(uint16_t *)((uint8_t *)&(dst) + 2));
L_rle_line_0343:
  do {
    runLen = end - ps;
    if (0x7f < runLen) {
      runLen = 0x80;
    }
    pps = ps;
    do {
      pps = pps + 1;
      if ((uint8_t *)(ps + runLen) <= pps) break;
    } while (*(uint8_t *)ps == *(uint8_t *)pps);
    c = pps - ps;
    if (c < 3) {
      ps = ps + 1;
      litLen = ps - (int)src;
      if (((byte)litLen < 0x80) && (ps < end)) goto L_rle_line_0343;
      *(byte *)pd = (byte)litLen - 1;
      for (; pd = pd + 1, litLen != 0; litLen = litLen + -1) {
        curByte = src;
        src = src + 1;
        *(uint8_t *)pd = *curByte;
      }
    }
    else {
      if (src != (uint8_t *)ps) {
        litLen = ps - (int)src;
        *(uint8_t *)pd = (char)litLen + 0xff;
        for (; pd = pd + 1, ps = (uint16_t)src, litLen != 0; litLen = litLen + -1) {
          curByte = src;
          src = src + 1;
          *(uint8_t *)pd = *curByte;
        }
      }
      outBytePtr = (uint8_t *)(pd + 1);
      *(char *)pd = '\x01' - (char)c;
      pd = pd + 2;
      *outBytePtr = *(uint8_t *)ps;
      src = (uint8_t *)(ps + c);
    }
    ps = (uint16_t)src;
    if (end <= src) {
      return pd - (int)(*(uint16_t *)((uint8_t *)&(dst) + 2));
    }
  } while( true );
}



/* 2d63:03b6 */

/* Backwards PCX-style RLE decoder: same control bytes as unrle (literal run of ctrl+1, 0x80 is a
   no-op, otherwise repeat the next byte ~ctrl+2 times), but the destination is filled downwards from
   dst.ofs+len-1 to dst.ofs.  The image keeps the destination in DI as a 16-bit offset (it wraps at 0)
   and compares it with the destination offset, so the same is done here. */
uint16_t __cdecl16far unrle_mirror(far_t src,far_t dst,uint16_t len)

{
  uint8_t far *s;
  uint8_t far *d;
  uint16_t dofs;
  uint8_t ctrl;
  uint16_t count;
  uint16_t i;
  uint8_t val;

  s = (uint8_t far *)MK_FP(src.seg,src.ofs);
  d = (uint8_t far *)MK_FP(dst.seg,0);
  dofs = dst.ofs + len - 1;
  for (;;) {
    ctrl = *s++;
    if (ctrl == 0x80) {
      continue;
    }
    if (ctrl < 0x80) {
      count = (uint16_t)ctrl + 1;
      for (i = 0; i < count; i++) {
        d[dofs--] = *s++;
      }
    }
    else {
      count = (uint16_t)(uint8_t)(~ctrl) + 2;
      val = *s++;
      for (i = 0; i < count; i++) {
        d[dofs--] = val;
      }
    }
    if (dofs < dst.ofs) {
      break;
    }
  }
  return (uint16_t)(s - (uint8_t far *)MK_FP(src.seg,src.ofs));
}



/* 2d63:03fc */

int16_t __cdecl16far drawLine2(char far *src, char far *dst, uint16_t count)

{
  /* Re-derived: reverse-order RLE line writer.  A control byte of 0x80 is skipped; below
     0x80 it starts a literal run of control+1 bytes (a zero byte copies nothing but still
     advances the destination), and 0x80 or above is a run of (0xff^control)+2 copies of the
     following byte, or a skip of that length when that byte is zero.  The destination walks
     downwards from the dst segment plus the fourth stack argument minus one. */
  byte *copyPtr;
  byte control;
  uint runLen;
  byte *prevPtr;
  byte *srcPtr;
  byte *dstPtr;

  dstPtr = (int)dst + count + -1;
  srcPtr = (byte *)src;
  do {
    do {
      prevPtr = srcPtr;
      srcPtr = prevPtr + 1;
      control = *prevPtr;
    } while (control == 0x80);
    if (control < 0x80) {
      runLen = (uint)(byte)(control + 1);
      do {
        copyPtr = srcPtr;
        srcPtr = srcPtr + 1;
        if (*copyPtr != 0) {
          *dstPtr = *copyPtr;
        }
        dstPtr = dstPtr + -1;
        runLen = runLen - 1;
      } while (runLen != 0);
    }
    else {
      runLen = (uint)(byte)((control ^ 0xff) + 2);
      copyPtr = srcPtr;
      srcPtr = prevPtr + 2;
      control = *copyPtr;
      if (control == 0) {
        dstPtr = dstPtr + -runLen;
      }
      else {
        for (; runLen != 0; runLen = runLen - 1) {
          copyPtr = dstPtr;
          dstPtr = dstPtr + -1;
          *copyPtr = control;
        }
      }
    }
  } while ((*(uint16_t *)((uint8_t *)&(dst) + 2)) <= dstPtr);
  return (int)srcPtr - (int)src;
}



/* 2d63:044e */

/* [R7] body shape: scan */

void __cdecl16far
driver_scan1(far_t buf,uint16_t count,uint8_t fill,uint8_t threshold,far_t pattern,uint16_t index)

{
  byte *patternPtr;        /* &pattern[index & 0xff] */
  uint8_t *dstPtr;         /* scratch store target */
  uint8_t pixel;           /* the byte read from the buffer */
  uint8_t *cursor;         /* running position in the buffer */
  uint16_t bufSeg;         /* segment half of buf */
  
  bufSeg = buf.seg;
  cursor = (uint8_t *)buf.ofs;
  if (fill == 0x0) {
    do {
      while (pixel = *cursor, pixel == 0x0) {
        cursor = cursor + 1;
        count = count - 1;
        if (count == 0) {
          return;
        }
      }
      patternPtr = (byte *)(index + pattern.ofs);
      index = index + 1 & 0xff;
      if (threshold <= *patternPtr) {
        pixel = 0x0;
      }
      dstPtr = cursor;
      cursor = cursor + 1;
      *dstPtr = pixel;
      count = count - 1;
    } while (count != 0);
  }
  else {
    do {
      while (*cursor != 0x0) {
        index = index + 1 & 0xff;
        if (*(byte *)(index + pattern.ofs) < threshold) {
          *cursor = fill;
          break;
        }
        dstPtr = cursor;
        cursor = cursor + 1;
        *dstPtr = 0x0;
        count = count - 1;
        if (count == 0) {
          return;
        }
      }
      count = count - 1;
      cursor = cursor + 1;
    } while (count != 0);
  }
  return;
}



/* 2d63:04b7 */

/* draws a line between two screen positions in one colour */

void __cdecl16far driver_drawLine(uint8_t *ofs1,int row1,uint8_t *ofs2,int row2,uint8_t colour,uint16_t arg6,uint16_t arg7,uint16_t arg8,uint16_t arg9)

{
  /* Re-derived from 2d63:04b7 (ip 0x4b7..0x598).  The 16-byte helper
     driver_drawLine_compute did only `bx = x + y*320; es = [bp+0x10]`, so inlining it makes
     this expressible: the two coordinates are ordered, then a Bresenham walk draws max+1
     pixels with a shallow or a steep variant chosen by which delta is larger, plus dedicated
     vertical and horizontal cases. */
  int x1;
  int y1;
  int x2;
  int y2;
  int dx;
  int dy;
  int max;
  int twoMinor;
  int step2;
  int err;
  uint16_t rowStep;
  uint16_t ofs;
  int i;
  int tmp;
  bool steep;

  x1 = (int)ofs1;
  y1 = row1;
  x2 = (int)ofs2;
  y2 = row2;
  rowStep = 0x140;

  dx = x2 - x1;
  if (dx == 0) {
    /* vertical: one pixel per row */
    dy = y2 - y1;
    if (dy < 0) {
      dy = -dy;
      y1 = y2;
    }
    ofs = (uint16_t)(x1 + (uint16_t)(y1 << 8) + (uint16_t)((uint16_t)(y1 << 8) >> 2));
    for (i = 0; i <= dy; i = i + 1) {
      *(unsigned char far *)MK_FP(arg6,ofs) = colour;
      ofs = (uint16_t)(ofs + 0x140);
    }
    return;
  }
  if (dx < 0) {
    dx = -dx;
    tmp = x1; x1 = x2; x2 = tmp;
    tmp = y1; y1 = y2; y2 = tmp;
  }
  dy = y2 - y1;
  if (dy == 0) {
    /* horizontal: dx + 1 pixels */
    ofs = (uint16_t)(x1 + (uint16_t)(y1 << 8) + (uint16_t)((uint16_t)(y1 << 8) >> 2));
    for (i = 0; i <= dx; i = i + 1) {
      *(unsigned char far *)MK_FP(arg6,(uint16_t)(ofs + i)) = colour;
    }
    return;
  }
  if (dy < 0) {
    dy = -dy;
    rowStep = (uint16_t)-0x140;
  }
  if (dy > dx) {
    tmp = dx; dx = dy; dy = tmp;
    steep = true;
  }
  else {
    steep = false;
  }
  max = dx;
  twoMinor = dy << 1;
  err = twoMinor - max;
  step2 = twoMinor - (max << 1);

  ofs = (uint16_t)(x1 + (uint16_t)(y1 << 8) + (uint16_t)((uint16_t)(y1 << 8) >> 2));
  for (i = 0; i <= max; i = i + 1) {
    *(unsigned char far *)MK_FP(arg6,ofs) = colour;
    ofs = (uint16_t)(ofs + 1);
    if (steep) {
      ofs = (uint16_t)(ofs + rowStep);
      if (err >= 0) {
        err = err + step2;
      }
      else {
        err = err + twoMinor;
        ofs = (uint16_t)(ofs - 1);
      }
    }
    else {
      if (err >= 0) {
        err = err + step2;
        ofs = (uint16_t)(ofs + rowStep);
      }
      else {
        err = err + twoMinor;
      }
    }
  }
  return;
}



/* 2d63:0599 */

/* [R5] only caller driver_drawLine */



/* 2d63:05a9 */

/* [R7] body shape: loop */

void __cdecl16far driver_loop1(uint x1,uint x2,uint16_t y,uint8_t colour,uint16_t dstSeg)

{
  uint8_t *outPtr;
  uint swapTmp;
  uint rowOfs;
  int n;
  uint8_t *runPtr;
  
  swapTmp = x2;
  if (x2 < x1) {
    x2 = x1;
    x1 = swapTmp;
  }
  rowOfs = CONCAT11((char)y,(char)(y >> 8));
  runPtr = (uint8_t *)(x1 + rowOfs + (rowOfs >> 2));
  for (n = (x2 - x1) + 1; n != 0; n = n + -1) {
    outPtr = runPtr;
    runPtr = runPtr + 1;
    *outPtr = colour;
  }
  return;
}



/* 2d63:05e5 */

/* fills the rectangle (x1,y1)-(x2,y2) with one colour */

void __cdecl16far
driver_fillRect(uint x1,uint y1,uint x2,uint y2,uint8_t colour,uint16_t dstSeg,uint16_t arg7,uint16_t arg8,uint16_t arg9,uint16_t arg10,uint16_t arg11)

{
  /* Re-derived from 2d63:05e5.  Normalises the corners, converts the top row to a video
     offset with the y*320 = (y<<8) + (y<<6) trick, then fills one row at a time and steps
     the destination by 0x140-width.  The destination segment comes from dstSeg
     (`mov es,[bp+0x10]` at 0x1FA1E) and the function returns nothing (`pop ax` before
     `retf` at 0x1FA7D restores AX rather than setting it). */
  uint8_t far *copyPtr;
  uint8_t far *dstPtr;
  uint savedY2;
  uint savedX2;
  uint yShift;
  int rows;
  int colCount;
  int width;

  savedY2 = y2;
  savedX2 = x2;
  if (x2 < x1) {
    x2 = x1;
    x1 = savedX2;
  }
  if (y2 < y1) {
    y2 = y1;
    y1 = savedY2;
  }
  yShift = CONCAT11((char)y1,(char)(y1 >> 8));
  dstPtr = MK_FP(dstSeg,x1 + yShift + (yShift >> 2));
  rows = (y2 - y1) + 1;
  width = (x2 - x1) + 1;
  colCount = width;
  do {
    for (; colCount != 0; colCount = colCount + -1) {
      copyPtr = dstPtr;
      dstPtr = dstPtr + 1;
      *copyPtr = colour;
    }
    dstPtr = dstPtr + (0x140 - width);
    rows = rows + -1;
    colCount = width;
  } while (rows != 0);
  return;
}



/* 2d63:0652 */

/* [R7] body shape: compute */

void __cdecl16far
driver_compute3(int ofs,byte y,uint8_t colour1,uint8_t colour2,uint16_t dstSeg)

{
  uint16_t *rowPtr;         /* the VRAM row the span is written to */
  
  rowPtr = (uint16_t *)(ofs + (uint)y * 0x140);
  *rowPtr = CONCAT11(colour1,colour1);
  *(uint8_t *)(rowPtr + 0xa0) = colour1;
  *(uint8_t *)((int)rowPtr + 0x141) = colour2;
  rowPtr[0x140] = CONCAT11(colour2,colour2);
  return;
}



/* 2d63:0687 */

/* [R7] body shape: compute */

void __cdecl16far
driver_compute4(int ofs,byte y,uint8_t colour1,uint8_t colour2,uint16_t dstSeg)

{
  uint16_t *rowPtr;         /* the VRAM row the span is written to */
  
  rowPtr = (uint16_t *)(ofs + (uint)y * 0x140);
  *rowPtr = CONCAT11(colour1,colour1);
  *(uint8_t *)((int)rowPtr + 0x141) = colour1;
  *(uint8_t *)(rowPtr + 0xa0) = colour2;
  rowPtr[0x140] = CONCAT11(colour2,colour2);
  return;
}



/* 2d63:06bf */

/* The INT 66h services below are the XMIDI/dig driver interface.  Ghidra renders a bare
   `int n` as `pc = swi(n); (*pc)();`, and the st_stubs.c swi() helper issues `int 21h`
   instead - so every one of these functions was performing a *DOS* call with an arbitrary
   AH (measured: a stray INT 21h from digSoundPlaying during the asset stage, after which the
   heap reported a bad pointer and DS/SS were left pointing at code segments).  The originals
   are plain `mov ax,<service> / int 66h` sequences, recovered below with their real service
   numbers and register arguments:

       0687:0000 0619 06bf  mov ax,0x689                  int 66h   (AL = playing)
       068b       06d1  mov ax,0x68b / lds si,[bp+6]      int 66h
       0694       06e6  mov ax,0x694 / lds si,[bp+6]      int 66h
       068f       06fb  mov ax,0x68f                     int 66h
       068a       070d  mov ax,0x68a / lds si,[bp+6]      int 66h
       0701       071e  signature check, then            int 66h
       0702       075f  mov ax,0x702 / mov bx,[bp+6]      int 66h
       0703       0774  mov ax,0x703 / mov bx,[bp+6] / mov cx,[bp+8]          int 66h
       0704       078c  mov ax,0x704 / bx / cx / si=[bp+0xa] / di=[bp+0xc]    int 66h
       0705       07aa  mov ax,0x705                     int 66h
       070c       07bc  mov ax,0x70c                     int 66h
       0710       07fb  mov ax,0x710 / bx=[bp+8] / cx=[bp+6] / dx=[bp+0xc] / si=[bp+0xa]  int 66h
       0697       0819  mov ax,0x697 / mov dx,[bp+6]      int 66h
       070f       082e  mov ax,0x70f / mov bx,[bp+6] / mov cx,[bp+8]          int 66h

   Every one of them saves es,ds,si,di around the call, so the handlers are free to clobber
   them. */

bool __cdecl16far digSoundPlaying(void)

{
  uint8_t playingRes;

  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x689
    int  0x66
    mov  playingRes,al
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return playingRes != 0;
}



/* 2d63:06d1 */

void __cdecl16far digPlayPreformatedSound(void)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x68b
    lds  si,[bp+6]
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:06e6 */

void __cdecl16far digPlayPreformatedData(void)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x694
    lds  si,[bp+6]
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:06fb */

void __cdecl16far digStopCurrentSound(void)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x68f
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:070d */

void __cdecl16far digPreformatSound(void)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x68a
    lds  si,[bp+6]
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:071e */

/* InstallCheck, re-derived from the original:

     0720 mov si,0x198 / xor ax,ax / mov ds,ax / lds si,[si]   ; the INT 66h vector
     0729 or si,si / je false
     072d sub si,6                                             ; the driver's signature
     0730 cmp [si],'MI' / jne kern
     0736 cmp [si+2],'DI' / jne kern
     073d mov ax,0x701 / int 66h / or ax,ax / jne true
     0748 cmp [si],'KE' / jne false / cmp [si+2],'RN' / jne false
     0755 mov ax,1                                             ; true

   i.e. "MIDI" requires AX=0701h to confirm IBMSND, "KERN" is accepted on the signature
   alone.  The earlier recovered form called swi(0x66) - a stray INT 21h - for the 0701h
   step. */

bool __cdecl16far digIsInstalled(void)

{
  uint16_t vecOfs;
  uint16_t vecSeg;
  uint16_t probeRes;

  asm {
    push ds
    mov  ax,0
    mov  ds,ax
    mov  si,0x198
    lds  si,dword ptr [si]
    mov  vecOfs,si
    mov  vecSeg,ds
    pop  ds
  }
  if (vecOfs == 0) {
    return false;
  }
  if ((*(uint16_t far *)MK_FP(vecSeg,vecOfs - 6) == 0x494d) &&
      (*(uint16_t far *)MK_FP(vecSeg,vecOfs - 4) == 0x4944)) {
    asm {
      mov ax,0x701
      int 0x66
      mov probeRes,ax
    }
    return probeRes != 0;
  }
  if ((*(uint16_t far *)MK_FP(vecSeg,vecOfs - 6) == 0x454b) &&
      (*(uint16_t far *)MK_FP(vecSeg,vecOfs - 4) == 0x4e52)) {
    return true;
  }
  return false;
}



/* 2d63:075f */

void __cdecl16far midPlaySequence(uint16_t sequence)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x702
    mov  bx,sequence
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:0774 */

void __cdecl16far midSegueSequence(void)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x703
    mov  bx,[bp+6]
    mov  cx,[bp+8]
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:078c */

void __cdecl16far midRegisterXMIDI(void)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x704
    mov  bx,[bp+6]
    mov  cx,[bp+8]
    mov  si,[bp+0xa]
    mov  di,[bp+0xc]
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:07aa */

void __cdecl16far midMidiStop(void)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x705
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:07bc */

void __cdecl16far midGetSequenceStatus(void)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x70c
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:07ce */

/* Same install check as digIsInstalled, but only the "MIDI" signature - no 0701h probe. */

bool __cdecl16far midIsLoaded(void)

{
  uint16_t vecOfs;
  uint16_t vecSeg;

  asm {
    push ds
    mov  ax,0
    mov  ds,ax
    mov  si,0x198
    lds  si,dword ptr [si]
    mov  vecOfs,si
    mov  vecSeg,ds
    pop  ds
  }
  if (vecOfs == 0) {
    return false;
  }
  if ((*(uint16_t far *)MK_FP(vecSeg,vecOfs - 6) == 0x494d) &&
      (*(uint16_t far *)MK_FP(vecSeg,vecOfs - 4) == 0x4944)) {
    return true;
  }
  return false;
}



/* 2d63:07fb */

void __cdecl16far midLoadDriver(void)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x710
    mov  bx,[bp+8]
    mov  cx,[bp+6]
    mov  dx,[bp+0xc]
    mov  si,[bp+0xa]
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:0819 */

void __cdecl16far digSetSterioPanning(void)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  dx,[bp+6]
    mov  ax,0x697
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:082e */

void __cdecl16far midSetRelativeValue(void)

{
  asm {
    push es
    push ds
    push si
    push di
    mov  ax,0x70f
    mov  bx,[bp+6]
    mov  cx,[bp+8]
    int  0x66
    pop  di
    pop  si
    pop  ds
    pop  es
  }
  return;
}



/* 2d63:0846 */

/* [R7] body shape: compute */

void __cdecl16far driver_compute5(uint16_t x1,byte y1,uint16_t x2,byte y2,uint16_t x3,byte y3,uint16_t arg7,uint16_t arg8)

{
  /* Re-derived from 2d63:0846 (ip 0x846..0x98a).  A scanline triangle fill: the three points
     are sorted by y (moving x with each swap), two DDA edges are set up by dividing the x span
     by the y span, and the area between the two cursors is filled one row at a time with
     |cursorB - cursorA| + 1 bytes.  The block that Ghidra split out as `driver_scan2` read this
     frame - its slots are restored here and the block is inlined at both call sites, so
     driver_scan2 no longer exists. */
  byte colour;
  byte tmpY;
  uint16_t tmpX;
  int dX;
  int span;
  uint16_t stepA;
  uint16_t stepB;
  byte remA;
  byte remB;
  byte errA;
  byte errB;
  byte deltaA;
  byte deltaB;
  int signA;
  int signB;
  uint16_t ofsA;
  uint16_t ofsB;
  unsigned char far *p;
  int i;
  int extent;
  int q;
  byte oldErr;

  colour = (byte)arg7;

  /* sort by y, carrying x */
  if (y2 < y1) {
    tmpY = y2; y2 = y1; y1 = tmpY;
    tmpX = x2; x2 = x1; x1 = tmpX;
  }
  if (y3 < y1) {
    tmpY = y3; y3 = y1; y1 = tmpY;
    tmpX = x3; x3 = x1; x1 = tmpX;
  }
  if (y3 < y2) {
    tmpY = y3; y3 = y2; y2 = tmpY;
    tmpX = x3; x3 = x2; x2 = tmpX;
  }

  /* B edge: x1 -> x3 over y1..y3 */
  dX = (int)(short)(x3 - x1);
  signB = (dX < 0) ? -1 : 1;
  deltaB = (byte)(y3 - y1);
  errB = (byte)(deltaB >> 1);
  if (deltaB != 0) {
    q = dX / (int)deltaB;
    stepB = (uint16_t)q + 0x140;
    span = dX - q * (int)deltaB;
    if (span < 0) {
      span = -span;
    }
    remB = (byte)span;
  }
  else {
    stepB = 0x140;
    remB = 0;
  }

  /* A edge: x1 -> x2 over y1..y2 */
  dX = (int)(short)(x2 - x1);
  signA = (dX < 0) ? -1 : 1;
  deltaA = (byte)(y2 - y1);
  errA = (byte)(deltaA >> 1);
  if (deltaA != 0) {
    q = dX / (int)deltaA;
    stepA = (uint16_t)q + 0x140;
    span = dX - q * (int)deltaA;
    if (span < 0) {
      span = -span;
    }
    remA = (byte)span;
  }
  else {
    stepA = 0x140;
    remA = 0;
  }

  ofsA = x1 + (uint16_t)(y1 << 8) + (uint16_t)((uint16_t)(y1 << 8) >> 2);
  ofsB = ofsA;

  if (deltaA != 0) {
    for (i = deltaA; i != 0; i = i - 1) {
      extent = (int)ofsB - (int)ofsA;
      if (extent >= 0) {
        p = MK_FP(arg8,ofsA);
        for (span = 0; span <= extent; span = span + 1) {
          *p = colour;
          p = p + 1;
        }
      }
      else {
        p = MK_FP(arg8,ofsA);
        for (span = 0; span <= -extent; span = span + 1) {
          *p = colour;
          p = p - 1;
        }
      }
      ofsA = ofsA + stepA;
      oldErr = errA;
      errA = (byte)(errA - remA);
      if (oldErr < remA) {
        ofsA = ofsA + signA;
        errA = (byte)(errA + deltaA);
      }
      ofsB = ofsB + stepB;
      oldErr = errB;
      errB = (byte)(errB - remB);
      if (oldErr < remB) {
        ofsB = ofsB + signB;
        errB = (byte)(errB + deltaB);
      }
    }
  }

  /* second segment: the A edge becomes x2 -> x3 over y2..y3, and the row count is
     delta+1 so that the last row is included */
  dX = (int)(short)(x3 - x2);
  signA = (dX < 0) ? -1 : 1;
  deltaA = (byte)(y3 - y2);
  errA = (byte)(deltaA >> 1);
  if (deltaA != 0) {
    q = dX / (int)deltaA;
    stepA = (uint16_t)q + 0x140;
    span = dX - q * (int)deltaA;
    if (span < 0) {
      span = -span;
    }
    remA = (byte)span;
  }
  else {
    stepA = 0x140;
    remA = 0;
  }
  ofsA = x2 + (uint16_t)(y2 << 8) + (uint16_t)((uint16_t)(y2 << 8) >> 2);

  for (i = (int)deltaA + 1; i != 0; i = i - 1) {
    extent = (int)ofsB - (int)ofsA;
    if (extent >= 0) {
      p = MK_FP(arg8,ofsA);
      for (span = 0; span <= extent; span = span + 1) {
        *p = colour;
        p = p + 1;
      }
    }
    else {
      p = MK_FP(arg8,ofsA);
      for (span = 0; span <= -extent; span = span + 1) {
        *p = colour;
        p = p - 1;
      }
    }
    ofsA = ofsA + stepA;
    oldErr = errA;
    errA = (byte)(errA - remA);
    if (oldErr < remA) {
      ofsA = ofsA + signA;
      errA = (byte)(errA + deltaA);
    }
    ofsB = ofsB + stepB;
    oldErr = errB;
    errB = (byte)(errB - remB);
    if (oldErr < remB) {
      ofsB = ofsB + signB;
      errB = (byte)(errB + deltaB);
    }
  }
  return;
}


/* 2d63:09c9 */

/* Fills the horizontal span x1..x2 at y, clipped to the given rect. */

void __cdecl16far driver_fillSpan(int x1,int x2,byte y,uint8_t colour,int *rect,uint16_t arg6)

{
  /* Re-derived from 2d63:09c9 (79 bytes, no calls).  Clips x1..x2 to rect[0]..rect[2] and y to the
     rect's +2/+6 bytes, then fills (hi-lo+1) bytes at MK_FP(rect[4], x + y*0x140).  The original
     loads rect with `lds`, and takes the destination segment from rect[4]; the export wrote the span
     through a near pointer, i.e. into DGROUP rather than the framebuffer. */
  int lo;
  int hi;
  uint count;
  uint8_t far *dst;

  lo = x1;
  hi = x2;
  if (x2 < x1) {
    lo = x2;
    hi = x1;
  }
  if (lo < rect[0]) {
    lo = rect[0];
  }
  if (rect[2] < hi) {
    hi = rect[2];
  }
  if ((hi - lo) < 0) {
    return;
  }
  if (y < *(uint8_t *)(rect + 1)) {
    return;
  }
  if (*(uint8_t *)(rect + 3) < y) {
    return;
  }
  count = (hi - lo) + 1;
  dst = (uint8_t far *)MK_FP((uint16_t)rect[4], lo + (uint)y * 0x140);
  while (count != 0) {
    *dst = colour;
    dst = dst + 1;
    count = count - 1;
  }
  return;
}



/* 2d63:0a18 */

uint8_t __cdecl16far vda_query(void)

{
  /* 2d63:0a18 is `push bp / mov bp,sp / mov ax,0x1600 / int 2fh / xor ah,ah / pop bp / retf`,
     i.e. the VDA query is INT 2Fh with AX=1600h and the answer is AL.  The previous body took
     `swi(0x2f)` - the handler's *address* - and called it with whatever AX happened to hold, which
     runs a random INT 2Fh subfunction and was crashing the process at the first prompt. */
  uint16_t res;

  asm {
    mov ax, 0x1600;
    int 0x2f;
    mov res, ax;
  }
  return (uint8_t)(res & 0xff);
}



/* 2d63:0a24 */

/* ORs a mask into every word of a rectangle of the map-flag array (row stride 0x128 bytes). */

void __cdecl16far driver_setMapFlagsRect(uint32_t buf,int x1,int y1,int x2,int y2,uint mask)

{
  /* Re-derived: OR `mask` into every word of the rectangle.  buf is the near offset of the
     map-flag plane and rows are 0x94 words (0x128 bytes) apart. */
  int rows;
  int colCount;
  int width;
  uint *dstPtr;
  uint *rowBase;

  dstPtr = (uint *)((int)buf + x1 * 2 + y1 * 0x128);
  rows = (y2 - y1) + 1;
  width = (x2 - x1) + 1;
  colCount = width;
  rowBase = dstPtr;
  do {
    do {
      *dstPtr = *dstPtr | mask;
      dstPtr = dstPtr + 1;
      colCount = colCount + -1;
    } while (colCount != 0);
    dstPtr = rowBase + 0x94;
    rows = rows + -1;
    colCount = width;
    rowBase = dstPtr;
  } while (rows != 0);
  return;
}



/* 2d63:0a67 */

/* ANDs every word of a rectangle of the map-flag array with a mask (row stride 0x128 bytes). */

void __cdecl16far driver_clearMapFlagsRect(uint32_t buf,int x1,int y1,int x2,int y2,uint mask,uint16_t arg7,uint16_t arg8)

{
  /* Re-derived: AND `mask` into every word of the rectangle - the twin of
     driver_setMapFlagsRect.  buf is the near offset of the map-flag plane and rows are
     0x94 words (0x128 bytes) apart. */
  int rows;
  int colCount;
  int width;
  uint *dstPtr;
  uint *rowBase;

  dstPtr = (uint *)((int)buf + x1 * 2 + y1 * 0x128);
  rows = (y2 - y1) + 1;
  width = (x2 - x1) + 1;
  colCount = width;
  rowBase = dstPtr;
  do {
    do {
      *dstPtr = *dstPtr & mask;
      dstPtr = dstPtr + 1;
      colCount = colCount + -1;
    } while (colCount != 0);
    dstPtr = rowBase + 0x94;
    rows = rows + -1;
    colCount = width;
    rowBase = dstPtr;
  } while (rows != 0);
  return;
}



/* 2d63:0aac */

/* decodes a full 320x200 run-length image (200 rows, 0x140 stride) */

void __cdecl16far driver_unrleScreen(far_t src,far_t dst)

{
  /* RLE screen decoder: 200 rows of 0x140 bytes.  Per row a chunk count, then that many
     chunks.  Control byte top bit clear -> `count, value`: replicate value count times.
     Top bit set -> `count` then -count literal bytes copied in order. */
  byte *rleSrc;
  byte *rowBase;
  byte *rleDst;
  byte runByte;
  byte chunkCount;
  uint n;
  int rowIndex;

  rleSrc = (byte *)src.ofs;
  rowBase = (byte *)dst.ofs;
  for (rowIndex = 200; rowIndex != 0; rowIndex = rowIndex - 1) {
    rleDst = rowBase;
    chunkCount = *rleSrc;
    rleSrc = rleSrc + 1;
    while (chunkCount != 0) {
      runByte = *rleSrc;
      if ((char)runByte < '\0') {
        rleSrc = rleSrc + 1;
        for (n = (uint)(byte)-runByte; n != 0; n = n - 1) {
          *rleDst = *rleSrc;
          rleDst = rleDst + 1;
          rleSrc = rleSrc + 1;
        }
      }
      else {
        for (n = (uint)runByte; n != 0; n = n - 1) {
          *rleDst = rleSrc[1];
          rleDst = rleDst + 1;
        }
        rleSrc = rleSrc + 2;
      }
      chunkCount = chunkCount - 1;
    }
    rowBase = rowBase + 0x140;
  }
}



/* 2d63:0af7 */

/* decodes a run-length sprite (header row offset + height, per-run x offsets) */

void __cdecl16far driver_unrleSprite(int far *spr, far_t dst)

{
  /* RLE sprite decoder with a per-chunk x-skip.  spr[0] is the source row, spr[1] the
     row count, the stream starts at spr+4.  A chunk is `skip, control`: the destination
     cursor advances by skip; a non-negative control copies that many literal bytes, a
     negative one replicates the following byte -control times and consumes it. */
  byte *rleSrc;
  byte *rowBase;
  byte *rleDst;
  byte runByte;
  byte chunkCount;
  byte runVal;
  uint n;
  int rowIndex;

  rowBase = (byte *)(dst.ofs + *spr * 0x140);
  rleSrc = (byte *)((int *)spr + 2);
  for (rowIndex = ((int *)spr)[1]; rowIndex != 0; rowIndex = rowIndex - 1) {
    rleDst = rowBase;
    chunkCount = *rleSrc;
    rleSrc = rleSrc + 1;
    while (chunkCount != 0) {
      rleDst = rleDst + *rleSrc;
      runByte = rleSrc[1];
      rleSrc = rleSrc + 2;
      if ((char)runByte < '\0') {
        runVal = *rleSrc;
        for (n = (uint)(byte)-runByte; n != 0; n = n - 1) {
          *rleDst = runVal;
          rleDst = rleDst + 1;
        }
        rleSrc = rleSrc + 1;
      }
      else {
        for (n = (uint)runByte; n != 0; n = n - 1) {
          *rleDst = *rleSrc;
          rleDst = rleDst + 1;
          rleSrc = rleSrc + 1;
        }
      }
      chunkCount = chunkCount - 1;
    }
    rowBase = rowBase + 0x140;
  }
}



/* 2d63:0b4d */

int __cdecl16far vgaDoSomethingWithPalette(int far *paletteData)

{
  undefined1 *lenPtr;
  int *entryPtr2;
  undefined1 countHi;
  int countVal;             /* the block count read from the palette data */
  int retVal;               /* the packed value the function returns */
  int repeatCount;
  int blocksLeft;
  int *palPtr;
  int curIndex;
  int startIndex;
  
  curIndex = 0;
  palPtr = (int *)paletteData + 1;
  countVal = *paletteData;
  for (blocksLeft = countVal; blocksLeft != 0; blocksLeft = blocksLeft + -1) {
    lenPtr = (undefined1 *)((int)palPtr + 1);
    countHi = (undefined1)((uint)countVal >> 8);
    startIndex = curIndex + CONCAT11(countHi,(char)*palPtr);
    palPtr = palPtr + 1;
    repeatCount = CONCAT11(countHi,*lenPtr);
    if (repeatCount == 0) {
      repeatCount = 0x100;
    }
    do {
      out(0x3c8,(char)startIndex);
      curIndex = startIndex + 1;
      out(0x3c9,(char)*palPtr);
      entryPtr2 = palPtr + 1;
      out(0x3c9,*(undefined1 *)((int)palPtr + 1));
      palPtr = (int *)((int)palPtr + 3);
      retVal = CONCAT11((char)((uint)startIndex >> 8),(char)*entryPtr2);
      out(0x3c9,(char)*entryPtr2);
      repeatCount = repeatCount + -1;
      startIndex = curIndex;
    } while (repeatCount != 0);
  }
  return retVal;
}



/* 2d63:0b8b */

/* DX = Input Status #1 Register.
   0x1 = DisplayDisabled Bit
   0x8 = Vertical Retrace */

uint8_t __cdecl16far vgaWaitVerticalRetrace(void)

{
  byte statusByte;          /* the VGA status port's byte */
  
  do {
    statusByte = in(0x3da);
  } while ((statusByte & 8) == 0);
  return statusByte;
}



/* 2d63:0b94 */

/* returns the low four bits of the argument */

uint __cdecl16far lowNibble(uint value,uint16_t arg2)

{
  return value & 0xf;
}



/* 2d63:0bad */

/* copies a run of words from the source to the destination */

void __cdecl16far driver_copyWords(far_t src,far_t dst,uint16_t count)

{
  uint16_t *srcPtr;
  uint16_t *dstPtr;
  uint16_t *curSrc;
  uint16_t *curDst;
  
  curSrc = (uint16_t *)src.ofs;
  curDst = (uint16_t *)dst.ofs;
  for (; count != 0; count = count - 1) {
    dstPtr = curDst;
    curDst = curDst + 1;
    srcPtr = curSrc;
    curSrc = curSrc + 1;
    *dstPtr = *srcPtr;
  }
  return;
}



/* 2d63:0bc8 */

/* zero-fills a run of words */

void __cdecl16far driver_zeroWords(far_t dst,uint16_t count)

{
  uint16_t *cur;            /* the word being cleared */
  uint16_t *p;              /* running destination pointer */
  
  p = (uint16_t *)dst.ofs;
  for (; count != 0; count = count - 1) {
    cur = p;
    p = p + 1;
    *cur = 0;
  }
  return;
}



/* 2d63:0bde */

/* [R7] body shape: loop */

void __cdecl16far driver_loop3(far_t src,far_t dst)

{
  char *outPtr;
  undefined1 countHi;
  int runCount;
  int byteCount;
  int spanCount;
  char *srcPtr;
  char *dstPtr;
  
  dstPtr = (char *)dst.ofs;
  srcPtr = (char *)(src.ofs + 2);
  runCount = *(int *)MK_FP(src.seg, src.ofs);
  for (spanCount = runCount; spanCount != 0; spanCount = spanCount + -1) {
    outPtr = srcPtr;
    srcPtr = srcPtr + 1;
    countHi = (undefined1)((uint)runCount >> 8);
    dstPtr = dstPtr + CONCAT11(countHi,*outPtr) * 3;
    runCount = CONCAT11(countHi,*srcPtr);
    if (*srcPtr == '\0') {
      runCount = 0x100;
    }
    for (byteCount = runCount * 3; srcPtr = srcPtr + 1, byteCount != 0; byteCount = byteCount + -1) {
      outPtr = dstPtr;
      dstPtr = dstPtr + 1;
      *outPtr = *srcPtr;
    }
  }
  return;
}


