/*
 * heap.c, overlay 32 - the stash heap: a paragraph-granular allocator over one big far block.
 * original: 6316:0000 - 6316:06ff (10 functions)
 *
 * heapInit grabs everything left in the far heap.  The arena [HeapMin, HeapMax) is a chain of
 * blocks laid out back to back; each starts on a paragraph with a header (heapblk_t) and the
 * caller's bytes begin at offset 4 of that paragraph, so every pointer handed out is seg:0004.
 *
 * A block records the segment of the block before it: in `prevUsed` while allocated (a non-zero
 * value marks the block as in use) and in `prevFree` while free (that word lies inside the user
 * bytes, so it is only valid for free blocks).  The first block is its own predecessor.
 *
 * heapAlloc places a block low (first fit, below HeapPtr); heapMalloc, used by the resource
 * cache, places it as high as possible (last fit, carved off the top of the block) and lowers
 * HeapPtr to the lowest cached block.
 */
#include "recovered.h"

typedef struct heapblk {
  uint16_t size;            /* +0: length in paragraphs, header included */
  uint16_t prevUsed;        /* +2: allocated: the previous block's segment; 0 = free */
  uint16_t pad[2];          /* +4: start of the caller's bytes */
  uint16_t prevFree;        /* +8: free: the previous block's segment */
} heapblk_t;

/* The header of the block at paragraph `seg`. */
#define BLK(seg)        ((heapblk_t far *)MK_FP(seg, 0))

/* Paragraphs for an allocation of `nbytes`: the 4-byte header, rounded up. */
#define PARAGRAPHS(nbytes) ((uint16_t)(((nbytes) + 0x13) >> 4))

/* The caller's pointer for the block at paragraph `seg` (seg:0004), built the way <dos.h>'s
   MK_FP does it. */
#define USER_PTR(seg)   ((void far *)((char _seg *)(seg) + (char near *)4))

#define HEAP_COPY_CHUNK 0xFF00u


/* 6316:0000 */

/* Nonzero (after reporting it) unless `block` is a seg:0004 pointer inside the arena. */
char heapIsBadPtr(void far *block)
{
  uint16_t seg;

  seg = FP_SEG(block);
  if (FP_OFF(block) != 4 || seg < HeapMin || seg >= HeapMax) {
    biosReadKey();
    printf("Bad Pointer %lx \r", seg);
    biosReadKey();
    return 1;
  }
  return 0;
}


/* 6316:0039 */

/* memmove of `count` bytes between far blocks larger than a segment, in chunks of 0xFF00. */
void heapMemmove(char far *dst, char far *src, uint32_t count)
{
  uint16_t n;

  while (count > 0) {
    dst = mkp(dst);
    src = mkp(src);
    if (count > HEAP_COPY_CHUNK) {
      n = HEAP_COPY_CHUNK;
    } else {
      n = (uint16_t)count;
    }
    _fmemmove(dst, src, n);
    dst += n;
    src += n;
    count -= n;
  }
}


/* 6316:00b1 */

/* Take all remaining far memory as the arena, as one free block. */
void heapInit(void)
{
  void far *core;
  uint16_t arena;

  core = farmalloc(coreleft() - 4);
  arena = FP_SEG(core);
  HeapMin = FP_SEG(core) + 1;
  BLK(HeapMin)->size = BLK(arena)->size - 1;    /* the farmalloc arena header's length */
  BLK(HeapMin)->prevUsed = 0;
  BLK(HeapMin)->prevFree = HeapMin;
  HeapMax = HeapMin + BLK(HeapMin)->size;
  HeapPtr = HeapMax;
  HeapReady = 1;
}


/* 6316:0121 */

/* The block after `entry` (the first block for 0), or 0 at the end of the arena or when the
   chain is corrupt (reported). */
uint16_t heapValidate(uint16_t entry)
{
  uint16_t next;
  uint16_t seg;
  uint16_t size;
  uint16_t prevUsed;
  uint16_t prevFree;

  if (entry == 0) {
    return HeapMin;
  }
  next = entry + BLK(entry)->size;
  if (next == HeapMax) {
    return 0;
  }
  if (next < HeapMin || next > HeapMax) {
    printf("Str %x %x  \r", entry, BLK(entry)->size, next);
    biosReadKey();
    seg = entry;
    size = BLK(seg)->size;
    prevUsed = BLK(seg)->prevUsed;
    prevFree = BLK(seg)->prevFree;
    printf("Bad heap @%x S%x Z%x P%x  \r", seg, size, prevUsed, prevFree);
    biosReadKey();
    return 0;
  }
  return next;
}


/* 6316:01b9 */

/* Tell the block after `entry` that `entry` now precedes it. */
void heapFreeSub(uint16_t entry)
{
  uint16_t next;

  next = heapValidate(entry);
  if (next != 0) {
    if (BLK(next)->prevUsed == 0) {
      BLK(next)->prevFree = entry;
    } else {
      BLK(next)->prevUsed = entry;
    }
  }
}


/* 6316:01ed */

/* First fit below HeapPtr; NULL when nothing fits. */
void far *heapAlloc(int32_t nbytes)
{
  uint16_t need;
  uint16_t entry;
  uint16_t size;
  uint16_t prevUsed;

  need = PARAGRAPHS(nbytes);
  entry = 0;
  for (;;) {
    entry = heapValidate(entry);
    if (entry == 0) {
      return NULL;
    }
    if (entry >= HeapPtr) {
      return NULL;
    }
    prevUsed = BLK(entry)->prevUsed;
    size = BLK(entry)->size;
    if (prevUsed == 0 && need <= size) {
      BLK(entry)->size = need;
      BLK(entry)->prevUsed = BLK(entry)->prevFree;
      if (need < size) {
        BLK(entry + need)->size = size - need;
        BLK(entry + need)->prevUsed = 0;
        BLK(entry + need)->prevFree = entry;
        heapFreeSub(entry + need);
      }
      return USER_PTR(entry);
    }
  }
}


/* 6316:02a4 */

/* Resize `block` in place when it shrinks or the following block is free and large enough;
   otherwise move it to a first-fit block below HeapPtr.  NULL when it cannot be done. */
void far *heapRealloc(void far *block, int32_t nbytes)
{
  uint16_t need;
  uint16_t copyParas;
  uint16_t freeSize;
  uint16_t freePrevUsed;
  uint16_t seg;
  uint16_t size;
  uint16_t nextSize;
  uint16_t entry;

  if (heapIsBadPtr(block)) {
    return NULL;
  }
  need = PARAGRAPHS(nbytes);
  seg = FP_SEG(block);
  size = BLK(seg)->size;
  if (need == size) {
    return block;
  }
  if (need < size) {
    /* shrink: the tail becomes free, merged with a free block after it */
    if (BLK(seg + size)->prevUsed == 0) {
      BLK(seg + need)->size = size - need + BLK(seg + size)->size;
    } else {
      BLK(seg + need)->size = size - need;
    }
    BLK(seg + need)->prevUsed = 0;
    BLK(seg + need)->prevFree = seg;
    BLK(seg)->size = need;
    heapFreeSub(seg + need);
    return block;
  }
  /* grow into a free block that follows */
  nextSize = BLK(seg + size)->size;
  if (BLK(seg + size)->prevUsed == 0 && size + nextSize >= need) {
    BLK(seg)->size = need;
    if (size + nextSize > need) {
      BLK(seg + need)->size = size + nextSize - need;
      BLK(seg + need)->prevUsed = 0;
      BLK(seg + need)->prevFree = seg;
      heapFreeSub(seg + need);
    } else {
      heapFreeSub(seg);
    }
    return block;
  }
  /* move */
  entry = 0;
  for (;;) {
    entry = heapValidate(entry);
    if (entry == 0) {
      return NULL;
    }
    if (entry >= HeapPtr) {
      return NULL;
    }
    freePrevUsed = BLK(entry)->prevUsed;
    freeSize = BLK(entry)->size;
    if (freePrevUsed == 0 && need <= freeSize) {
      BLK(entry)->size = need;
      BLK(entry)->prevUsed = BLK(entry)->prevFree;
      if (need < freeSize) {
        BLK(entry + need)->size = freeSize - need;
        BLK(entry + need)->prevUsed = 0;
        BLK(entry + need)->prevFree = entry;
        heapFreeSub(entry + need);
      } else {
        heapFreeSub(entry);
      }
      copyParas = size < need ? size : need;
      heapMemmove(USER_PTR(entry), block, ((int32_t)copyParas << 4) - 4);
      heapFree(block);
      return USER_PTR(entry);
    }
  }
}


/* 6316:04ec */

/* Last fit: the top `need` paragraphs of the highest free block that is large enough.
   HeapPtr follows the lowest block handed out.  NULL when nothing fits. */
void far *heapMalloc(int32_t nbytes)
{
  uint16_t need;
  uint16_t blkSize;
  uint16_t prevUsed;
  uint16_t size;
  uint16_t prev;
  uint16_t entry;
  uint16_t best;

  need = PARAGRAPHS(nbytes);
  entry = 0;
  best = 0;
  for (;;) {
    entry = heapValidate(entry);
    if (entry == 0) {
      break;
    }
    prevUsed = BLK(entry)->prevUsed;
    size = BLK(entry)->size;
    if (prevUsed == 0 && need <= size) {
      best = entry;
    }
  }
  if (best == 0) {
    return NULL;
  }
  blkSize = BLK(best)->size;
  prev = BLK(best)->prevFree;
  if (need < blkSize) {
    BLK(best)->size = blkSize - need;
    prev = best;
    best += blkSize - need;
  }
  BLK(best)->size = need;
  BLK(best)->prevUsed = prev;
  heapFreeSub(best);
  if (best < HeapPtr) {
    HeapPtr = best;
  }
  return USER_PTR(best);
}


/* 6316:05aa */

/* Walk the whole chain (heapValidate reports corruption) and list the free blocks. */
void heapValidateAll(void)
{
  uint16_t size;
  uint16_t prevFree;
  uint16_t entry;
  uint16_t prevUsed;

  entry = 0;
  for (;;) {
    entry = heapValidate(entry);
    if (entry == 0) {
      break;
    }
    size = BLK(entry)->size;
    prevUsed = BLK(entry)->prevUsed;
    prevFree = BLK(entry)->prevFree;
    if (prevUsed == 0) {
      printf("@%x S%x Z%x P%x  \r", entry, size, prevUsed, prevFree);
      biosReadKey();
    }
  }
}


/* 6316:0600 */

/* Release `block`, merging it with a free block after and a free block before it. */
void heapFree(void far *block)
{
  uint16_t prev;
  uint16_t seg;
  uint16_t size;

  if (heapIsBadPtr(block)) {
    return;
  }
  seg = FP_SEG(mkp(block));
  size = BLK(seg)->size;
  prev = BLK(seg)->prevUsed;
  if (prev == 0) {
    printf("%lx already free \r", block);
    biosReadKey();
    return;
  }
  if (seg + size < HeapMax && BLK(seg + size)->prevUsed == 0) {
    size += BLK(seg + size)->size;
  }
  if (prev != seg && BLK(prev)->prevUsed == 0) {
    size += BLK(prev)->size;
    seg = prev;
    prev = BLK(seg)->prevFree;
  }
  BLK(seg)->prevFree = prev;
  BLK(seg)->prevUsed = 0;
  BLK(seg)->size = size;
  heapFreeSub(seg);
}
