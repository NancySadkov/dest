/*
 * ovc17_stash.c - the stash: STRONG.DAT access, the resource cache and the far heap front end.
 * original: 474a:0000 - 474a:161f (26 functions)
 *
 * File 0 of the stash is STRONG.DAT.  At start-up as much of it as fits is copied to XMS
 * (FMXmsHandle bytes) and then EMS (FMEmsHandle bytes); stshRead serves the copied prefix
 * from upper memory and the rest from disk.
 *
 * Resource records (cte_t) whose bytes are cached on the heap are kept on an LRU list; when an
 * allocation fails, fmOutOfMemory / fmMallocRecover evict cached bytes (and the audio driver's
 * buffers) until it succeeds.
 */
#include "recovered.h"

#define STSH_FILES      544
#define STSH_UNKNOWN    0x7FFFFFFFL     /* StshSizes[] entry not yet measured */
#define STSH_CHUNK      0xC000u         /* largest single read() */

/* Advance a far pointer by `n` bytes, carrying into the segment (paragraph arithmetic). */
#define FP_ADVANCE(p, n) \
  ((void far *)MK_FP(FP_SEG(p) + (unsigned)((unsigned long)(n) >> 4), \
                     FP_OFF(p) + ((unsigned)(n) & 0xF)))


/* 474a:0000 */

/* Open stash file `file_id` and forget any cached read position. */
int stshOpen(int file_id)
{
  StshHandles[file_id] = open_wait_unlock_and_disk(StshNames[file_id]);
  StshPtrs[file_id] = 0;
  return file_id;
}


/* 474a:004e */

void stshClose(int file_id)
{
  if (StshHandles[file_id] != -1) {
    close(StshHandles[file_id]);
  }
  StshHandles[file_id] = -1;
}


/* 474a:008f */

/* Read up to `count` bytes of stash file `file_id` at its current position into `buf`.  The
   request is clipped to the end of the file.  For STRONG.DAT the part that was copied to XMS/EMS
   is served from there.  Returns the number of requested bytes that were NOT read because of
   the clipping (0 for a full read). */
unsigned long stshRead(int file_id, void far *buf, unsigned long count)
{
  unsigned long requested;
  unsigned long remaining;
  unsigned long chunk;
  unsigned long himem;
  char far *dst;
  unsigned n;
  unsigned got;
  int fd;

  requested = count;
  if (StshPtrs[file_id] >= StshSizes[file_id]) {
    return count;
  }
  if (StshPtrs[file_id] + count > StshSizes[file_id]) {
    count = StshSizes[file_id] - StshPtrs[file_id];
  }
  remaining = count;
  if (file_id == 0) {
    if (StshPtrs[0] < FMXmsHandle) {
      if (FMXmsHandle - StshPtrs[0] > remaining) {
        chunk = remaining;
      } else {
        chunk = FMXmsHandle - StshPtrs[0];
      }
      xms_copyFromBlock(mkp(buf), StshPtrs[file_id], chunk);
      StshPtrs[0] += chunk;
      remaining -= chunk;
      buf = FP_ADVANCE(buf, chunk);
    }
    if (remaining != 0 && FMXmsHandle + FMEmsHandle > StshPtrs[0]) {
      himem = FMXmsHandle + FMEmsHandle;
      if (himem - StshPtrs[0] > remaining) {
        chunk = remaining;
      } else {
        chunk = FMXmsHandle + FMEmsHandle - StshPtrs[0];
      }
      ems_memmove1(mkp(buf), StshPtrs[0] - FMXmsHandle, chunk);
      StshPtrs[0] += chunk;
      remaining -= chunk;
      buf = FP_ADVANCE(buf, chunk);
    }
    if (FMXmsHandle + FMEmsHandle <= StshPtrs[0]) {
      lseek(StshHandles[0], StshPtrs[0], SEEK_SET);
    }
    if (remaining == 0) {
      return requested - count;
    }
  }
  fd = StshHandles[file_id];
  dst = buf;
  while (remaining > 0) {
    n = remaining > STSH_CHUNK ? STSH_CHUNK : (unsigned)remaining;
    got = read(fd, dst, n);
    if (got != n) {
      printf("File read error %s \r", StshNames[file_id]);
      biosReadKey();
      break;
    }
    remaining -= got;
    dst = mkp(dst + got);
    StshPtrs[file_id] += got;
  }
  return requested - count;
}


/* 474a:0470 */

/* Measure every stash file, then copy as much of STRONG.DAT as fits into XMS and EMS. */
void stshInit(void)
{
  int i;
  int fd;
  long size;

  _fmemset(StshHandles, 0xFF, sizeof(StshHandles));
  _fmemset(StshBytes, 0, sizeof(StshBytes));
  for (i = 0; i < STSH_FILES; i++) {
    fd = open_wait_unlock_and_disk(StshNames[i]);
    if (fd >= 0) {
      size = filelength(fd);
      close(fd);
    } else {
      size = 0;
    }
    StshSizes[i] = size;
    StshPtrs[i] = 0;
  }
  FMXmsHandle = xms_init();
  FMEmsHandle = ems_init();
  if (FMXmsHandle != 0) {
    if (StshSizes[0] < FMXmsHandle) {
      stshInit_scan(StshSizes[0]);
      FMXmsHandle = StshSizes[0];
    }
    fmReadIntoHimem(StshNames[0], 0, 0, FMXmsHandle);
  }
  if (FMEmsHandle != 0 && StshSizes[0] > FMXmsHandle) {
    if (FMXmsHandle + FMEmsHandle > StshSizes[0]) {
      FMEmsHandle = StshSizes[0] - FMXmsHandle;
      ems_realloc(FMEmsHandle);
    }
    fmReadIntoHimem(StshNames[0], FMXmsHandle, 1, FMEmsHandle);
  } else {
    if (FMEmsHandle != 0) {
      ems_realloc(0);
    }
    FMEmsHandle = 0;
  }
}


/* 474a:067b */

/* Position stash file `file_id`.  STRONG.DAT positions inside the XMS/EMS copy need no
   lseek(); stshRead serves them from upper memory. */
void stshSeek(int file_id, long ofs)
{
  if (file_id == 0) {
    if (FMEmsHandle + FMXmsHandle <= (unsigned long)ofs) {
      lseek(StshHandles[file_id], ofs, SEEK_SET);
    }
  } else {
    lseek(StshHandles[file_id], ofs, SEEK_SET);
  }
  StshPtrs[file_id] = ofs;
}


/* 474a:06fe */

long stshTell(int file_id)
{
  return StshPtrs[file_id];
}


/* 474a:0718 */

/* Release a block from stshAlloc.  The 64 KB stash buffer is never released. */
void stshFree(void far *block)
{
  if (block != StshBuf) {
    if (HeapReady) {
      heapFree(block);
    } else {
      farfree(block);
    }
  }
}


/* 474a:075a */

/* Allocate `nbytes` (normalised far pointer).  The 0xFA0F request is the shared stash buffer,
   allocated once.  On failure fmOutOfMemory evicts caches and the allocation is retried;
   NULL is returned only when nothing more can be freed. */
void far *stshAlloc(unsigned long nbytes)
{
  void far *block;

  if (nbytes == 0xFA0FL) {
    if (StshBuf == NULL) {
      StshBuf = farmalloc(nbytes);
    }
    return StshBuf;
  }
  fmFreeAudio(0);
  if (nbytes == 0) {
    stExit(0x1C);
  }
  do {
    if (HeapReady) {
      block = heapAlloc(nbytes);
    } else {
      block = farmalloc(nbytes);
    }
    if (block == NULL && !fmOutOfMemory(nbytes)) {
      return NULL;
    }
  } while (block == NULL);
  return mkp(block);
}


/* 474a:0822 */

void far *stshRealloc(void far *block, unsigned long nbytes)
{
  void far *p;

  if (block == NULL) {
    return stshAlloc(nbytes);
  }
  fmFreeAudio(0);
  if (nbytes == 0) {
    stExit(0x13);
  }
  do {
    if (HeapReady) {
      p = heapRealloc(block, nbytes);
    } else {
      p = farrealloc(block, nbytes);
    }
    if (p == NULL && !fmOutOfMemory(nbytes)) {
      return NULL;
    }
  } while (p == NULL);
  return p;
}


/* 474a:08d1 */

/* Allocate for the resource cache; on failure evict one cached resource and retry. */
void far *fmMalloc(unsigned long nbytes)
{
  void far *p;

  fmFreeAudio(0);
  if (nbytes == 0) {
    stExit(0x1C);
  }
  do {
    if (HeapReady) {
      p = heapMalloc(nbytes);
    } else {
      p = farmalloc(nbytes);
    }
    if (p == NULL && !fmMallocRecover()) {
      return NULL;
    }
  } while (p == NULL);
  return p;
}


/* 474a:0953 */

/* sprintf into the next of eight rotating heap strings and return it. */
char far *fmVsprintf(char *fmt, ...)
{
  va_list ap;
  int len;
  char buf[200];

  FMRingIndex = (FMRingIndex + 1) & 7;
  va_start(ap, fmt);
  len = vsprintf(buf, fmt, ap);
  FMRingBuf[FMRingIndex] = strcpy(stshRealloc(FMRingBuf[FMRingIndex], (long)(len + 1)), buf);
  return FMRingBuf[FMRingIndex];
}


/* 474a:09df */

char *stsprintf(char *dst, char *fmt, ...)
{
  va_list ap;

  va_start(ap, fmt);
  vsprintf(dst, fmt, ap);
  return dst;
}


/* 474a:0a10 */

void clean_ring_buffer(void)
{
  unsigned char i;

  for (i = 0; i < 8; i++) {
    if (FMRingBuf[i] != NULL) {
      stshFree(FMRingBuf[i]);
    }
    FMRingBuf[i] = NULL;
  }
}


/* 474a:0a6a */

void initStshTables(void)
{
  int i;

  _fmemset(StshBytes, 0, sizeof(StshBytes));
  for (i = 0; i < STSH_FILES; i++) {
    StshSizes[i] = STSH_UNKNOWN;
  }
}


/* 474a:0aa7 */

/* Size of stash file `file_id`, measured on first use. */
long stshFilesize(int file_id)
{
  int fd;

  if (StshSizes[file_id] == STSH_UNKNOWN) {
    fd = open_wait_unlock_and_disk(StshNames[file_id]);
    StshSizes[file_id] = filelength(fd);
    close(fd);
  }
  return StshSizes[file_id];
}


/* 474a:0b26 */

/* Uniform value in 0..n-1 from the 8-bit generator. */
unsigned char randBelow(int n)
{
  return (unsigned)(rand8() * n) >> 8;
}


/* 474a:0b38 */

/* Create a file, retrying while DOS reports a sharing/lock violation (0x20) or a network busy
   condition (0x37). */
int creat_wait_unlock_and_disk(char *filename)
{
  int fd;
  int err;

  do {
    ioErrorHndlrInstall();
    fd = _creat(filename, 0);
    err = ioErrorHndlrUninstall();
  } while (fd == -1 && (err == 0x20 || err == 0x37));
  return fd;
}


/* 474a:0b70 */

/* Open a file read-only, retrying while DOS reports a sharing/lock violation (0x20) or a
   network busy condition (0x37). */
int open_wait_unlock_and_disk(char *filename)
{
  int fd;
  int err;

  do {
    ioErrorHndlrInstall();
    fd = _open(filename, O_RDONLY | O_DENYNONE);
    err = ioErrorHndlrUninstall();
  } while (fd == -1 && (err == 0x20 || err == 0x37));
  return fd;
}


/* 474a:0ba8 */

/* Copy a file (optionally skipping `skip` bytes and capped at `limit` bytes) into the XMS block
   (useEms == 0) or the EMS block, staging it through a conventional buffer of at most 48 KB. */
void fmReadIntoHimem(char *filename, long skip, char useEms, unsigned long limit)
{
  void far *buf;
  long remaining;
  long dst;
  int fd;
  unsigned n;

  fd = open_wait_unlock_and_disk(filename);
  if (fd < 0) {
    return;
  }
  remaining = filelength(fd);
  if (skip != 0) {
    lseek(fd, skip, SEEK_SET);
    remaining -= skip;
  }
  if ((unsigned long)remaining > limit) {
    remaining = limit;
  }
  if (remaining > (long)STSH_CHUNK) {
    buf = stshAlloc(STSH_CHUNK);
  } else {
    buf = stshAlloc(remaining);
  }
  dst = 0;
  while (remaining != 0) {
    if (remaining > (long)STSH_CHUNK) {
      n = STSH_CHUNK;
    } else {
      n = (unsigned)remaining;
    }
    n = read(fd, buf, n);
    if (n == 0 || n == (unsigned)-1) {
      break;
    }
    if (useEms) {
      ems_memmove2(dst, buf, (unsigned long)n);
    } else {
      xms_copyToBlock(dst, buf, (unsigned long)n);
    }
    dst += n;
    remaining -= n;
  }
  close(fd);
  stshFree(buf);
}


/* Move `rec` to the most-recently-used end of the resource cache list. */
#define CACHE_TOUCH(rec) \
  { \
    cte_t far *next_ = (rec)->next; \
    cte_t far *prev_ = (rec)->prev; \
    if (prev_ != NULL) { \
      prev_->next = next_; \
    } \
    if (next_ != NULL) { \
      next_->prev = prev_; \
    } else { \
      StshCacheTail = prev_; \
    } \
    (rec)->next = StshCacheHead; \
    (rec)->prev = NULL; \
    StshCacheHead->prev = (rec); \
    StshCacheHead = (rec); \
  }


/* 474a:0cf8 */

/* The bytes of resource `rec`, loading them into the cache on first use.  A record that is not
   file-backed is returned as is. */
void far *stshLoadGfx(cte_t far *rec)
{
  rec = mkp(rec);
  if (rec->inlined) {
    return rec;
  }
  if (mkp(StshCacheHead) != rec) {
    CACHE_TOUCH(rec);
  }
  if (rec->data == NULL) {
    rec->data = fmMalloc(rec->sz);
    if (rec->data == NULL) {
      stExit(0x47);
    }
    stshSeek(StshStrongDatHnd, rec->u.ofs);
    stshRead(StshStrongDatHnd, rec->data, rec->sz);
  }
  return rec->data;
}


/* 474a:0e9b */

/* A private, freshly allocated copy of resource `rec` (NULL when it cannot be allocated).  The
   cached copy is created on the way when the heap has room for it. */
void far *stash_loadFromStrongDat(cte_t far *rec)
{
  void far *buf;
  char cached;

  rec = mkp(rec);
  if (rec->inlined) {
    return rec;
  }
  buf = fmMalloc(rec->sz);
  if (buf == NULL) {
    return NULL;
  }
  if (rec->data != NULL) {
    memcpy(buf, rec->data, (unsigned)rec->sz);
    cached = 1;
  } else {
    stshSeek(StshStrongDatHnd, rec->u.ofs);
    stshRead(StshStrongDatHnd, buf, rec->sz);
    rec->data = heapMalloc(rec->sz);
    if (rec->data != NULL) {
      memcpy(rec->data, buf, (unsigned)rec->sz);
      cached = 1;
    } else {
      cached = 0;
    }
  }
  if (cached && mkp(StshCacheHead) != rec) {
    CACHE_TOUCH(rec);
  }
  return buf;
}


/* 474a:10ac */

/* Entry `index` of a resource table: the index'th link of an inlined chain, or the bytes of the
   index'th record of a file-backed array. */
void far *stash_copyPalette(cte_t far *rec, unsigned char index)
{
  unsigned i;

  if (rec == NULL) {
    stExit(0x0B);
  }
  if (rec->inlined) {
    for (i = 0; i < index; i++, rec = rec->u.link) {
      if (rec == NULL) {
        stExit(0x0B);
      }
    }
    if (rec == NULL) {
      stExit(0x0B);
    }
    return rec;
  }
  return stshLoadGfx(rec + index);
}


/* 474a:1133 */

/* HeapPtr := the lowest segment still holding cached resource bytes. */
void fmRewindHeapPtr(void)
{
  cte_t far *rec;
  unsigned lowest;

  lowest = 0xFFFF;
  for (rec = StshCacheTail; rec != NULL; rec = rec->prev) {
    if (rec->data != NULL && FP_SEG(rec->data) < lowest) {
      lowest = FP_SEG(rec->data);
    }
  }
  HeapPtr = lowest;
}


/* 474a:1196 */

/* Free memory for fmMalloc: the audio buffers first, then the least recently used cached
   resource.  Returns 0 only while audio is busy and nothing could be freed. */
unsigned char fmMallocRecover(void)
{
  cte_t far *rec;
  unsigned seg;

  if (fmFreeAudio(0)) {
    return 1;
  }
  for (rec = StshCacheTail; rec != NULL; rec = rec->prev) {
    if (rec->data != NULL) {
      stshFree(rec->data);
      seg = FP_SEG(rec->data);
      rec->data = NULL;
      if (HeapPtr == seg) {
        fmRewindHeapPtr();
      }
      return 1;
    }
  }
  if (fmFreeAudio(1)) {
    return 1;
  }
  if (audioBusy) {
    return 0;
  }
  stExit(0x15);
  return 1;
}


/* 474a:1254 */

/* Drop every cached resource and the audio buffers. */
void fmFree(void)
{
  cte_t far *rec;
  unsigned seg;

  fmFreeAudio(1);
  for (rec = StshCacheTail; rec != NULL; rec = rec->prev) {
    if (rec->data != NULL) {
      stshFree(rec->data);
      seg = FP_SEG(rec->data);
      rec->data = NULL;
      if (HeapPtr == seg) {
        fmRewindHeapPtr();
      }
    }
  }
}


/* 474a:12dc */

/* Make room for an allocation of `nbytes` that just failed.  Every cached resource below the
   segment the block would need is evicted; if none is, the lowest-placed one above it is.
   Returns 0 only while audio is busy and nothing could be freed. */
unsigned char fmOutOfMemory(long nbytes)
{
  cte_t far *rec;
  cte_t far *lowestRec;
  unsigned long need;
  unsigned limit;
  unsigned lowest;
  unsigned secondLowest;
  char freed;

  if (fmFreeAudio(0)) {
    return 1;
  }
  need = ((nbytes + 0x13) >> 4) + HeapPtr;
  limit = need >= 0x10000L ? 0xFFFF : (unsigned)need;
  /* the second test reads MUSHandle's segment too, as the original does */
  if (((MUSHandle.ofs | MUSHandle.seg) != 0 && MUSHandle.seg < need) ||
      ((DIGHandle.ofs | DIGHandle.seg) != 0 && MUSHandle.seg < need)) {
    fmFreeAudio(1);
  }
  secondLowest = 0xFFFF;
  HeapPtr = 0xFFFF;
  lowest = 0xFFFF;
  freed = 0;
  for (rec = StshCacheTail; rec != NULL; rec = rec->prev) {
    if (rec->data != NULL) {
      if (FP_SEG(rec->data) < limit) {
        stshFree(rec->data);
        rec->data = NULL;
        freed = 1;
      } else {
        if (FP_SEG(rec->data) < lowest) {
          secondLowest = lowest;
          lowest = FP_SEG(rec->data);
          lowestRec = rec;
        }
        if (FP_SEG(rec->data) < HeapPtr) {
          HeapPtr = FP_SEG(rec->data);
        }
      }
    }
  }
  if (!freed) {
    if (lowest == 0xFFFF) {
      if (fmFreeAudio(1)) {
        return 1;
      }
      if (audioBusy) {
        return 0;
      }
      stExit(0x14);
    }
    stshFree(lowestRec->data);
    lowestRec->data = NULL;
    HeapPtr = secondLowest;
  }
  return 1;
}
