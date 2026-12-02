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
  uint16_t nextBlk;         /* heapValidate(entry): the block after this one */

  /* 6316:01B9..01EC:

        01BE mov di,[bp+6] / 01C1 push di / call heapValidate    ; si = next block
        01CB or si,si / je 01e9                                  ; invalid -> return
        01CF mov es,si / 01D1 cmp word ptr es:[2],0               ; next->next == 0 ?
        01D9 mov es,si / 01DB mov word ptr es:[8],di              ; next->self = entry
        01E2 mov es,si / 01E4 mov word ptr es:[2],di              ; else next->next = entry

     The recovered form read and wrote `_DATA + 2` and `__C0_ASM_CopyRight + 4` - DGROUP offsets and a
     code label - where the original uses ES = next block. */
  nextBlk = heapValidate((int)entry);
  if (nextBlk != 0) {
    if (*(uint16_t far *)MK_FP(nextBlk,2) == 0) {
      *(uint16_t far *)MK_FP(nextBlk,8) = entry;
    }
    else {
      *(uint16_t far *)MK_FP(nextBlk,2) = entry;
    }
  }
  return;
}



/* 6316:01ed */
uint32_t * __cdecl16far heapAlloc(uint32_t *retStorage,uint32_t nbytes)

{
  uint16_t needP;           /* di: paragraphs needed, (nbytes + 0x13) >> 4 */
  uint16_t entry;           /* si: the block being examined */
  uint16_t nextBlk;         /* [bp-4]: block->next (+2) */
  uint16_t sizeBlk;         /* [bp-2]: block->size (+0) */

  /* 6316:01ED..02A3, instruction for instruction:

        01F5 mov dx,[bp+8] / mov ax,[bp+6] / 01FB add ax,0x13 / adc dx,0
        0201 mov cl,4 / 0203 lcall 0,0xa93        ; >> 4  -> paragraphs
        0208 mov di,ax                            ; needP
        020A xor si,si                            ; entry = 0
        020C push si / call heapValidate          ; entry = heapValidate(entry)
        0221 cmp si,[0x9266] / jb 022d            ; entry >= HeapPtr -> 0
        022D mov es,si / mov ax,es:[2]            ; nextBlk  (block->next)
        0236 mov es,si / mov ax,es:[0]            ; sizeBlk  (block->size)
        023F cmp [bp-4],0 / jne 020c              ; block in use -> next
        0245 cmp di,[bp-2] / ja 020c              ; too small -> next
        024A mov es,si / mov es:[0],di            ; block->size = needP
        0251 mov es,si / mov ax,es:[8] / mov es:[2],ax   ; block->next = block->self
        025D cmp di,[bp-2] / jae 0296             ; exact fit -> done
        0262 mov ax,si / add ax,di / mov es,ax / mov es:[0],dx  ; new->size = size - needP
        0272 .. mov es:[2],0 / 027F .. mov es:[8],si            ; new->next = 0, new->self = entry
        028A mov ax,si / add ax,di / call heapFreeSub           ; free the remainder
        0296 mov dx,si / mov ax,4                 ; return segment:offset = entry:4

     The recovered form dereferenced those block fields through segment 0 (`*(T *)0x0`,
     `_DATA + 2`, `__C0_ASM_CopyRight + 4`) because ES had been lost, so the stash heap read
     and wrote the IVT instead of the block headers. */
  needP = (uint16_t)((nbytes + 0x13) >> 4);
  entry = 0;
  for (;;) {
    entry = heapValidate((int)entry);
    if (entry == 0) {
      return (uint32_t *)0x0;
    }
    if (entry >= HeapPtr) {
      return (uint32_t *)0x0;
    }
    nextBlk = *(uint16_t far *)MK_FP(entry,2);
    sizeBlk = *(uint16_t far *)MK_FP(entry,0);
    if (nextBlk != 0) {
      continue;
    }
    if (needP > sizeBlk) {
      continue;
    }
    *(uint16_t far *)MK_FP(entry,0) = needP;
    *(uint16_t far *)MK_FP(entry,2) = *(uint16_t far *)MK_FP(entry,8);
    if (needP >= sizeBlk) {
      return (uint32_t *)MK_FP(entry,4);
    }
    *(uint16_t far *)MK_FP(entry + needP,0) = sizeBlk - needP;
    *(uint16_t far *)MK_FP(entry + needP,2) = 0;
    *(uint16_t far *)MK_FP(entry + needP,8) = entry;
    heapFreeSub((uint16_t)(entry + needP));
    return (uint32_t *)MK_FP(entry,4);
  }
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
  uint16_t needP;           /* [bp-2]: (nbytes + 0x13) >> 4 */
  uint16_t entry;           /* si: heapValidate walk */
  uint16_t best;            /* di: the last block that fits */
  uint16_t nextBlk;         /* [bp-6]: block->next */
  uint16_t sizeBlk;         /* [bp-8]: block->size */
  uint16_t blkSize;         /* [bp-4]: the chosen block's size */
  uint16_t selfSeg;         /* [bp-0xa]: the chosen block's +8 word */

  /* 6316:04EC..05A9:

        04FA add ax,0x13 / adc dx,0 / 0500 mov cl,4 / 0502 lcall 0,0xa93   ; needP
        050A xor si,si / 050C xor di,di                                    ; entry = best = 0
        050E push si / call heapValidate / 0516 mov si,ax / 051A je 0542
        051C mov es,si / mov ax,es:[2] / mov [bp-6],ax                     ; next
        0525 mov es,si / mov ax,es:[0] / mov [bp-8],ax                     ; size
        052E cmp [bp-6],0 / jne 050e                                       ; in use -> next
        0534 mov ax,[bp-2] / cmp ax,[bp-8] / ja 050e                       ; too small -> next
        053C mov di,si                                                     ; best = entry
        0542 or di,di / jne 054c                                           ; none -> return 0
        054C mov es,di / mov ax,es:[0] / mov [bp-4],ax                     ; blkSize
        0555 mov es,di / mov ax,es:[8] / mov [bp-0xa],ax                   ; self
        055E mov ax,[bp-2] / cmp ax,[bp-4] / jae 057d                      ; exact -> no split
        0566 mov es,di / sub ax,[bp-2] / mov es:[0],ax                     ; best->size = blkSize-needP
        0572 mov [bp-0xa],di / 0575 add di,ax                              ; self = best, best += remainder
        057D mov es,di / mov ax,[bp-2] / mov es:[0],ax                     ; best->size = needP
        0586 mov es,di / mov ax,[bp-0xa] / mov es:[2],ax                   ; best->next = self
        058F push di / call heapFreeSub(best)
        0597 cmp di,[0x9266] / jae 05a1 / 059D mov [0x9266],di             ; HeapPtr
        05A1 mov dx,di / mov ax,4                                          ; return best:4

     The recovered form selected through `*(long *)0x0` / `_DATA + 2`, i.e. segment 0, so the walk and
     the split both corrupted the IVT.  Note this allocator hands out the *end* of a split block, which
     is why it returns `best:4` after advancing `best`. */
  needP = (uint16_t)((nbytes + 0x13) >> 4);
  entry = 0;
  best = 0;
  for (;;) {
    entry = heapValidate((int)entry);
    if (entry == 0) break;
    nextBlk = *(uint16_t far *)MK_FP(entry,2);
    sizeBlk = *(uint16_t far *)MK_FP(entry,0);
    if (nextBlk != 0) continue;
    if (needP > sizeBlk) continue;
    best = entry;
  }
  if (best == 0) {
    return (far_t *)0x0;
  }
  blkSize = *(uint16_t far *)MK_FP(best,0);
  selfSeg = *(uint16_t far *)MK_FP(best,8);
  if (needP < blkSize) {
    *(uint16_t far *)MK_FP(best,0) = blkSize - needP;
    selfSeg = best;
    best = (uint16_t)(best + (blkSize - needP));
  }
  *(uint16_t far *)MK_FP(best,0) = needP;
  *(uint16_t far *)MK_FP(best,2) = selfSeg;
  heapFreeSub(best);
  if (best < HeapPtr) {
    HeapPtr = best;
  }
  return (far_t *)MK_FP(best,4);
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
  uint16_t freeSeg;         /* the block's segment (si after mkp) */
  uint16_t size;            /* di: the coalesced size */
  uint16_t nextBlk;         /* [bp-2]: the block's free-list link */
  uint16_t linkSeg;         /* the segment the free list is relinked to */

  /* 6316:0600..06C6, step by step:

        0608 push [bp+8] / push [bp+6] / call heapIsBadPtr / 0615 or al,al / je 061c
        061C push [bp+8] / push [bp+6] / lcall 0xe0,0x25        ; mkp(ptr) -> DX:AX
        062A mov si,dx                                          ; freeSeg = normalised segment
        062C mov es,si / mov di,es:[0]                          ; size    = block->size
        0633 mov es,si / mov ax,es:[2] / mov [bp-2],ax          ; nextBlk = block->next
        063C cmp [bp-2],0 / jne 065b                            ; already free -> report
        0642 printf("%lx already free") / biosReadKey() / return
        065B mov ax,si / add ax,di / cmp ax,[0x9262] / jae 067e ; size merge only below HeapMax
        066B mov es,ax / cmp word ptr es:[2],0 / jne 067e       ; and the next block is free
        0679 add di,es:[0]                                      ; size += next->size
        067E cmp [bp-2],si / je 06a2                            ; next == self -> no below merge
        0683 mov es,[bp-2] / cmp word ptr es:[2],0 / jne 06a2   ; next->next != 0 -> no merge
        068E add di,es:[0]                                      ; size += next->size
        0696 mov si,[bp-2] / 0699 mov es,si / mov ax,es:[8] / mov [bp-2],ax
        06A2 mov es,si / mov ax,[bp-2] / mov es:[8],ax          ; block->self = link
        06AB mov es,si / mov word ptr es:[2],0                  ; block->next = 0
        06B4 mov es,si / mov word ptr es:[0],di                 ; block->size = size
        06BB push si / call heapFreeSub

     The recovered form read and wrote the header through segment 0 (`*(int *)0x0`) and through
     `_DATA + 2` / `__C0_ASM_CopyRight + 4`, and never assigned `freeSeg` at all.  `mkp` normalises a
     far pointer onto offset 0..15, so the segment it yields is `seg + (ofs >> 4)`. */
  if (heapIsBadPtr(ptr)) {
    return;
  }
  freeSeg = (uint16_t)(ptr.seg + (ptr.ofs >> 4));
  size = *(uint16_t far *)MK_FP(freeSeg,0);
  nextBlk = *(uint16_t far *)MK_FP(freeSeg,2);
  if (nextBlk == 0) {
    printf("%lx already free \r",ptr.ofs,ptr.seg);
    ovr_biosReadKey();
    return;
  }
  if ((freeSeg + size < HeapMax) && (*(uint16_t far *)MK_FP(freeSeg + size,2) == 0)) {
    size = (uint16_t)(size + *(uint16_t far *)MK_FP(freeSeg + size,0));
  }
  linkSeg = nextBlk;
  if ((nextBlk != freeSeg) && (*(uint16_t far *)MK_FP(nextBlk,2) == 0)) {
    size = (uint16_t)(size + *(uint16_t far *)MK_FP(nextBlk,0));
    linkSeg = *(uint16_t far *)MK_FP(nextBlk,8);
    freeSeg = nextBlk;
  }
  *(uint16_t far *)MK_FP(freeSeg,8) = linkSeg;
  *(uint16_t far *)MK_FP(freeSeg,2) = 0;
  *(uint16_t far *)MK_FP(freeSeg,0) = size;
  heapFreeSub(freeSeg);
  return;
}


