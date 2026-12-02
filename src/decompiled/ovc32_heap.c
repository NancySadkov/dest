/*
 * ovc32_heap.c - recovered from STRONG.EXE
 * memory block: OVC32_heap.c
 * range: 6316:0000 - 6316:06ff
 * functions: 10
 */
#include "recovered.h"


/* 6316:0000 */

bool __cdecl16far heapIsBadPtr(far_t ptr)

{
  bool isValid;             /* whether the block passes the checks */
  
  if (((ptr.ofs == 4) && (HeapMin <= ptr.seg)) && (ptr.seg < HeapMax)) {
    isValid = false;
  }
  else {
    ovr_biosReadKey();
    printf("Bad Pointer %lx \r",ptr.seg);
    ovr_biosReadKey();
    isValid = true;
  }
  return isValid;
}



/* 6316:0039 */

void __cdecl16far
heapMemmove(uint8_t *dstOfs,uint16_t dstSeg,uint8_t *srcOfs,uint16_t srcSeg,uint countLo,int countHi)

{
  uint32_t *dstPtr;         /* ovr_mkp's result for the destination */
  uint32_t *srcPtr;         /* ovr_mkp's result for the source */
  uint16_t dxVal;         /* the value the image carries in DX */
  uint16_t dstSegTmp;       /* DX, the destination segment */
  uint16_t srcSegTmp;       /* a copy of it for the source side */
  uint16_t siArg;           /* the value the image leaves in SI */
  uint count;
  
  for (; (dstSegTmp = dxVal, countLo != 0 || (srcSeg != 0)); srcSeg = srcSeg - count) {
    dstPtr = ovr_mkp((uint32_t *)dstOfs,dstSeg,siArg);
    srcSegTmp = dstSegTmp;
    srcPtr = ovr_mkp((uint32_t *)srcOfs,(*(uint16_t *)((uint8_t *)&(srcOfs) + 2)),siArg);
    if ((countLo != 0) || (count = srcSeg, 0xff00 < srcSeg)) {
      count = 0xff00;
    }
    dxVal = srcSegTmp;
    _fmemmove((char far *)MK_FP(dstSegTmp,dstPtr),(char far *)MK_FP(srcSegTmp,srcPtr),count);
    dstOfs = (uint8_t *)((int)dstPtr + count);
    srcOfs = (uint8_t *)CONCAT22(srcSegTmp,(uint8_t *)((int)srcPtr + count));
    countLo = countLo - (srcSeg < count);
    dstSeg = dstSegTmp;
  }
  return;
}



/* 6316:00b1 */

void __cdecl16far heapInit(void)

{
  uint32_t core;
  far_t *blk;
  uint16_t coreSeg;
  uint16_t coreSize;

  /* 6316:00b1..0120.  The original reserves everything left above the program:

        00B7 lcall 0,0x1412            ; coreleft()
        00BC sub ax,4 / sbb dx,0
        00C2 push dx / push ax
        00C4 lcall 0,0x1842            ; farmalloc(nbytes) -> DX:AX
        00CC mov [bp-2],dx             ; the block's segment
        00D8 mov ax,[bp-2] / inc ax
        00DC mov [0x9264],ax           ; HeapMin = segment + 1
        00DF mov es,[bp-6] / 00E2 mov ax,es:[0] / 00E6 dec ax
        00E7 mov es,[0x9264] / 00EB mov es:[0],ax   ; HeapMin->size = coreSize - 1
        00F3 mov es:[2],0              ; HeapMin->next = 0
        00FE mov ax,[0x9264] / 0101 mov es:[8],ax   ; HeapMin->self = HeapMin
        010C add ax,es:[0] / 0111 mov [0x9262],ax   ; HeapMax = HeapMin + size
        0117 mov [0x9266],ax           ; HeapPtr = HeapMax
        011A mov byte ptr [0x61b0],1   ; HeapReady = 1

     The recovered form lost ES (writing `*(int *)0x0 = *(int *)0x0 - 1`, i.e. 0000:0000 - the
     divide-error vectors) and took HeapMin from an uninitialised `stackTop`, so the stash heap was
     never described correctly.  The block header is {size at +0, next at +2, self at +8}. */
  core = (uint32_t)coreleft((long *)&core);
  core = core - 4;
  blk = farmalloc((far_t *)core,0);
  coreSeg = SEG_OF(blk);
  HeapMin = coreSeg + 1;
  coreSize = *(uint16_t far *)MK_FP(coreSeg,0);
  *(uint16_t far *)MK_FP(HeapMin,0) = coreSize - 1;
  *(uint16_t far *)MK_FP(HeapMin,2) = 0;
  *(uint16_t far *)MK_FP(HeapMin,8) = HeapMin;
  HeapMax = HeapMin + *(uint16_t far *)MK_FP(HeapMin,0);
  HeapPtr = HeapMax;
  HeapReady = 1;
  return;
}



/* 6316:0121 */

uint16_t __cdecl16far heapValidate(int entry)

{
  uint16_t blockEnd;        /* the block's end offset, validated against the heap */
  uint16_t blockSize;

  /* 6316:0121..01B8.  The original reads the block's size through ES = entry:

        0129 mov si,[bp+6] / 012C or si,si / jne 0136
        0130 mov ax,[0x9264]                    ; entry 0 -> HeapMin
        0136 mov es,si / 0138 mov ax,si / 013A add ax,es:[0]   ; blockEnd = entry + size
        013F mov di,ax / 0141 cmp di,[0x9262] / jne 014b       ; == HeapMax -> 0
        014B cmp di,[0x9264] / jb 0157
        0151 cmp di,[0x9262] / jbe 01b3                         ; in range -> return blockEnd
        0157 .. printf("Str ...") / biosReadKey() / printf("Bad heap ...") / biosReadKey() -> 0

     The recovered form read the size as `*(int *)0x0`, i.e. through segment 0 - the IVT - instead of
     the block, so every walk computed a nonsense next block and the stash heap could never satisfy an
     allocation. */
  blockEnd = HeapMin;
  if (entry != 0) {
    blockSize = *(uint16_t far *)MK_FP(entry,0);
    blockEnd = entry + blockSize;
    if (blockEnd == HeapMax) {
      blockEnd = 0;
    }
    else if ((blockEnd < HeapMin) || (HeapMax < blockEnd)) {
      printf("Str %x %x  \r",entry,blockSize);
      ovr_biosReadKey();
      printf("Bad heap @%x S%x Z%x P%x  \r",entry,blockSize,
             *(uint16_t far *)MK_FP(entry,2),*(uint16_t far *)MK_FP(entry,8));
      ovr_biosReadKey();
      blockEnd = 0;
    }
  }
  return blockEnd;
}



/* 6316:01b9 */

void __cdecl16far heapFreeSub(uint16_t entry)

{
  uint16_t validRes;        /* heapValidate's verdict */
  
  validRes = heapValidate(entry);
  if (validRes != 0) {
    if (*(int *)((int)(uint32_t *)&_DATA + 2) == 0) {
      *(uint16_t *)((byte *)__C0_ASM_CopyRight + 4) = entry;
    }
    else {
      *(uint16_t *)((int)(uint32_t *)&_DATA + 2) = entry;
    }
  }
  return;
}



/* 6316:01ed */
uint32_t * __cdecl16far heapAlloc(uint32_t *retStorage,uint32_t nbytes)

{
  long *plVar1;
  long *plVar2;
  uint16_t siArg;
  uint16_t entry;
  long *diArg;
  uint32_t shiftHi;         /* the high word of the value being shifted */
  uint8_t shiftCount;       /* the shift count handed to LXRSH_at_ */
  
  plVar2 = LXRSH_at_(diArg,CONCAT22((int)((ulong)shiftHi >> 0x10),siArg),
                     shiftCount);
  entry = 0;
  while( true ) {
    entry = heapValidate(entry);
    if (entry == 0) {
      return (uint32_t *)0x0;
    }
    if (HeapPtr <= entry) break;
    plVar1 = (long *)*(uint *)0x0;
    if ((*(int *)((int)(uint32_t *)&_DATA + 2) == 0) && (plVar2 <= plVar1)) {
      *(uint16_t *)0x0 = (uint16_t)plVar2;   /* hand fix: 2-byte slot */
      *(uint16_t *)((int)(uint32_t *)&_DATA + 2) =
           *(uint16_t *)((byte *)__C0_ASM_CopyRight + 4);
      if (plVar2 < plVar1) {
        *(int *)0x0 = (int)plVar1 - (int)plVar2;
        *(uint16_t *)((int)(uint32_t *)&_DATA + 2) = 0;
        *(uint16_t *)((byte *)__C0_ASM_CopyRight + 4) = entry;
        heapFreeSub(entry + (int)plVar2);
      }
      return (uint32_t *)__C0_ASM_CopyRight;
    }
  }
  return (uint32_t *)0x0;
}


/* 6316:02a4 */
long * __cdecl16far heapRealloc(long *retStorage,long block,long nbytes)

{
  long *plVar1;
  far_t ptr;
  far_t blockPtr;
  bool isBad;               /* heapIsBadPtr's verdict */
  long *plVar3;
  long *plVar4;
  int blockSize;            /* the block's size, from the header word */
  int borrowBase;           /* zero, so the expression at the resize becomes a borrow */
  uint16_t siArg;
  uint16_t entry;
  long *diArg;
  uint32_t packHi;          /* the high word of the packed argument */
  long lVar6;
  uint8_t shiftCount;       /* the shift count handed to LXRSH_at_ */
  byte s;
  
  lVar6 = CONCAT22((int)((ulong)packHi >> 0x10),siArg);
  ptr.seg = (uint16_t)block;
  ptr.ofs = (uint16_t)retStorage;
  isBad = heapIsBadPtr(ptr);
  if (isBad) {
    retStorage = (long *)0x0;
  }
  else {
    plVar3 = LXRSH_at_(diArg,lVar6,shiftCount);
    plVar4 = (long *)*(uint *)0x0;
    if (plVar3 != plVar4) {
      if (plVar3 < plVar4) {
        if (*(int *)((int)(uint32_t *)&_DATA + 2) == 0) {
          *(int *)0x0 = (int)plVar4 + (*(int *)0x0 - (int)plVar3);
        }
        else {
          *(int *)0x0 = (int)plVar4 - (int)plVar3;
        }
        *(uint16_t *)((int)(uint32_t *)&_DATA + 2) = 0;
        *(uint16_t *)((byte *)__C0_ASM_CopyRight + 4) = (uint16_t)block;
        *(uint16_t *)0x0 = (uint16_t)plVar3;   /* hand fix: 2-byte slot */
        heapFreeSub((uint16_t)block + (int)plVar3);
      }
      else {
        blockSize = *(int *)0x0;
        lVar6 = CONCAT22(blockSize,(int)lVar6);
        if ((*(int *)((int)(uint32_t *)&_DATA + 2) == 0) &&
           (plVar3 <= (long *)((int)plVar4 + blockSize))) {
          *(uint16_t *)0x0 = (uint16_t)plVar3;   /* hand fix: 2-byte slot */
          if (plVar3 < (long *)((int)plVar4 + blockSize)) {
            *(int *)0x0 = (int)plVar4 + (blockSize - (int)plVar3);
            *(uint16_t *)((int)(uint32_t *)&_DATA + 2) = 0;
            *(uint16_t *)((byte *)__C0_ASM_CopyRight + 4) = (uint16_t)block;
            heapFreeSub((uint16_t)block + (int)plVar3);
          }
          else {
            heapFreeSub((uint16_t)block);
          }
        }
        else {
          entry = 0;
          do {
            entry = heapValidate(entry);
            s = (byte)plVar4;
            if (entry == 0) {
              return (long *)0x0;
            }
            if (HeapPtr <= entry) {
              return (long *)0x0;
            }
            plVar1 = (long *)*(uint *)0x0;
          } while ((*(int *)((int)(uint32_t *)&_DATA + 2) != 0) || (plVar1 < plVar3));
          *(uint16_t *)0x0 = (uint16_t)plVar3;   /* hand fix: 2-byte slot */
          *(uint16_t *)((int)(uint32_t *)&_DATA + 2) =
               *(uint16_t *)((byte *)__C0_ASM_CopyRight + 4);
          if (plVar3 < plVar1) {
            *(int *)0x0 = (int)plVar1 - (int)plVar3;
            *(uint16_t *)((int)(uint32_t *)&_DATA + 2) = 0;
            *(uint16_t *)((byte *)__C0_ASM_CopyRight + 4) = entry;
            heapFreeSub(entry + (int)plVar3);
          }
          else {
            heapFreeSub(entry);
          }
          borrowBase = 0;
          plVar4 = LXLSH_at_(diArg,lVar6,s);
          heapMemmove((byte *)__C0_ASM_CopyRight,entry,
                      (uint8_t *)CONCAT22((uint16_t)block,retStorage),
                      (uint16_t)(plVar4 + -1),
                      borrowBase + -1 + (uint)((long *)((int)(uint32_t *)&_DATA + 3U) < plVar4),
                      (int)diArg);
          blockPtr.seg = (uint16_t)block;
          blockPtr.ofs = (uint16_t)retStorage;
          heapFree(blockPtr);
          retStorage = (long *)__C0_ASM_CopyRight;
        }
      }
    }
  }
  return retStorage;
}


/* 6316:04ec */
far_t * __cdecl16far heapMalloc(far_t *retStorage,uint32_t nbytes)

{
  long *plVar1;
  long *plVar2;
  far_t far *pfVar3;
  uint16_t siArg;           /* the value the image leaves in SI */
  uint16_t blockOfs;        /* the block offset heapValidate walks */
  uint16_t freedOfs;        /* the offset handed to heapFreeSub */
  long *diArg;              /* the left operand the image leaves in DI */
  uint16_t bestBlock;       /* the last block that passed validation */
  uint32_t argWord;         /* the caller's 32-bit argument */
  uint16_t topWord;         /* the free-list head's high word */
  uint8_t shiftArg;         /* the shift LXRSH_at_ is given */
  
  plVar2 = LXRSH_at_(diArg,CONCAT22((int)((ulong)argWord >> 0x10),siArg),
                     shiftArg);
  blockOfs = 0;
  bestBlock = 0;
  while( true ) {
    blockOfs = heapValidate(blockOfs);
    if (blockOfs == 0) break;
    if ((*(int *)((int)(uint32_t *)&_DATA + 2) == 0) && (plVar2 <= (long *)*(uint *)0x0)) {
      bestBlock = blockOfs;
    }
  }
  if (bestBlock == 0) {
    pfVar3 = (far_t far *)0x0;
  }
  else {
    plVar1 = (long *)*(uint *)0x0;
    freedOfs = bestBlock;
    topWord = *(uint16_t *)((byte *)__C0_ASM_CopyRight + 4);
    if (plVar2 < plVar1) {
      *(int *)0x0 = (int)plVar1 - (int)plVar2;
      freedOfs = (int)plVar1 + (bestBlock - (int)plVar2);
      topWord = bestBlock;
    }
    *(uint16_t *)0x0 = (uint16_t)plVar2;   /* hand fix: 2-byte slot */
    *(uint16_t *)((int)(uint32_t *)&_DATA + 2) = topWord;
    heapFreeSub(freedOfs);
    if (freedOfs < HeapPtr) {
      HeapPtr = freedOfs;
    }
    pfVar3 = (far_t far *)__C0_ASM_CopyRight;
  }
  return pfVar3;
}


/* 6316:05aa */

void __cdecl16far heapValidateAll(void)

{
  uint16_t entry;
  
  entry = 0;
  while( true ) {
    entry = heapValidate(entry);
    if (entry == 0) break;
    if (*(int *)((int)(uint32_t *)&_DATA + 2) == 0) {
      printf("@%x S%x Z%x P%x  \r");
      ovr_biosReadKey();
    }
  }
  return;
}



/* 6316:0600 */

void __cdecl16far heapFree(far_t ptr)

{
  uint16_t dseg;
  bool badPtr;
  uint16_t freeSeg;          /* DX at entry: the segment being freed */
  uint16_t diArg;           /* the value the image leaves in DI */
  int ofsDelta;             /* the block's size, accumulated across the merge test */
  uint16_t linkSeg;         /* the free-list segment being relinked */
  
  badPtr = heapIsBadPtr(ptr);
  if (!badPtr) {
    ovr_mkp((uint32_t *)ptr.ofs,ptr.seg,diArg);
    ofsDelta = *(int *)0x0;
    dseg = *(uint16_t *)((int)(uint32_t *)&_DATA + 2);
    if (dseg == 0) {
      printf("%lx already free \r");
      ovr_biosReadKey();
    }
    else {
      if ((freeSeg + ofsDelta < HeapMax) && (*(int *)((int)(uint32_t *)&_DATA + 2) == 0)) {
        ofsDelta = ofsDelta + *(int *)0x0;
      }
      linkSeg = dseg;
      if ((dseg != freeSeg) && (*(int *)((int)(uint32_t *)&_DATA + 2) == 0)) {
        ofsDelta = ofsDelta + *(int *)0x0;
        linkSeg = *(uint16_t *)((byte *)__C0_ASM_CopyRight + 4);
        freeSeg = dseg;
      }
      *(uint16_t *)((byte *)__C0_ASM_CopyRight + 4) = linkSeg;
      *(uint16_t *)((int)(uint32_t *)&_DATA + 2) = 0;
      *(int *)0x0 = ofsDelta;
      heapFreeSub(freeSeg);
    }
  }
  return;
}


