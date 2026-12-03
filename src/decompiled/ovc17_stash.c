/*
 * ovc17_stash.c - recovered from STRONG.EXE
 * memory block: OVC17_stash.c
 * range: 474a:0000 - 474a:161f
 * functions: 26
 */
#include "recovered.h"


/* 474a:0000 */

uint16_t __cdecl16far stshOpen(uint16_t file_id)

{
  int fh;

  /* The name comes from `StshNames[file_id]` (the pool restored in st_globals9.c), whose entries
     carry the original's DGROUP segment, so only the offset half is usable - the recovered form
     read the table through `(uint16_t *)(file_id * 4)`, i.e. DGROUP:0, exactly the bug stshInit
     had.  The two `StshPtrs` clears below also drop the pointer's segment with `(int)`. */
  fh = open_wait_unlock_and_disk
                 ((char *)MK_FP(_DS,(uint16_t)StshNames[file_id]),0);
  ((int far *)StshHandles)[file_id] = fh;
  *(uint16_t far *)((char far *)&StshPtrs[file_id] + 2) = 0;
  *(uint16_t far *)((char far *)&StshPtrs[file_id]) = 0;
  return file_id;
}



/* 474a:004e */

void __cdecl16far stshClose(uint16_t file_id)

{
  if (((int far *)StshHandles)[file_id] != -1) {
    close(((int far *)StshHandles)[file_id]);
  }
  ((int far *)StshHandles)[file_id] = -1;
  return;
}



/* 474a:008f */

/* Returns the number of requested bytes that could not be read (0 when the whole request was
   satisfied).  The original takes five words - res at [bp+6], the destination far pointer at
   [bp+8]/[bp+0xa] and a 32-bit want at [bp+0xc]/[bp+0xe] (grabLbm calls it as `push 0 / push 4 /
   push ss / push &buf / push di`) - and returns DX:AX = want - remaining. */

uint32_t __cdecl16far stshRead(uint16_t res,void far *dst,uint32_t want)

{
  uint32_t wantTotal;       /* [bp-4]:[bp-6], the want before the clamp */
  uint32_t left;            /* [bp-0xc]/[bp-0xe], the bytes still to read */
  uint32_t pos;             /* StshPtrs[res] */
  uint32_t size;            /* StshSizes[res] */
  uint32_t memEnd;          /* FMXmsHandle + FMEmsHandle, the end of the resident window */
  uint32_t dstLin;          /* the destination, kept as a linear address */
  uint16_t fd;
  uint16_t rdsz;
  uint16_t readed;

  wantTotal = want;
  dstLin = ((uint32_t)ST_SEG(dst) << 4) + ST_OFF(dst);
  pos = (uint32_t)StshPtrs[res];
  size = StshSizes[res];

  /* 0x00c4..0x00d4: nothing left in the resource - the original returns `want` unchanged */
  if (pos >= size) {
    return wantTotal;
  }

  /* 0x00dd..0x013c: clamp the request to what the resource still holds */
  if (want > size - pos) {
    want = size - pos;
  }
  left = want;

  /* 0x014b: res 0 is the strong.dat stream, read from the resident window first */
  if (res == 0) {
    memEnd = FMXmsHandle + FMEmsHandle;

    /* The two window copies (XMS at 0x0152, EMS at 0x0236) only run when the corresponding
       handle is non-zero.  stshInit leaves both zero on this configuration (ems_init reports
       "no upper memory" and xms_init opens nothing), exactly like the original on a machine
       without upper memory, so the position goes straight to the file tail below.  Recovering
       those two loops is a separate step; the original's tests are `pos < FMXmsHandle` and
       `pos < FMXmsHandle + FMEmsHandle`. */

    /* 0x033f..0x0384: outside the window - point the shared file handle at the position */
    if (memEnd <= pos) {
      lseek(((int far *)StshHandles)[0],(long)pos,0);
    }
  }

  /* 0x039d..0x045c: the file loop shared by every res */
  if (left != 0) {
    fd = ((int far *)StshHandles)[res];
    while (left != 0) {
      rdsz = (left > 0xc000L) ? 0xc000 : (uint16_t)left;
      readed = read(fd,MK_FP((uint16_t)(dstLin >> 4),(uint16_t)(dstLin & 0xf)),rdsz);
      if (readed != rdsz) {
        /* 0x03f2: the original names the resource, then waits for a key */
        printf("File read error %s \r",(char far *)MK_FP(_DS,(uint16_t)StshNames[res]));
        ovr_biosReadKey();
        break;
      }
      left = left - readed;
      dstLin = dstLin + readed;
      pos = pos + readed;
      StshPtrs[res] = (long)pos;
    }
  }
  return wantTotal - left;
}




/* 474a:0470 */
void __cdecl16far stshInit(void)

{
  long *retStorage;
  uint retVal;              /* the value every return path produces */
  uint16_t file_id;
  uint32_t *diArg;          /* the value the image leaves in DI */
  uint32_t flen;
  uint16_t szlo;
  uint16_t szhi;
  
  /* The two clears below belong to the stash pointer/size arrays, which the original keeps in its
     own far data segment (0x1ef4:0x2420 and 0x1ef4:0x0880 - the same segment its Entities pointer
     uses).  0x1ef4 is a *runtime* segment in the original; in this build the same constant lands
     inside our own image (it is below load base 0x0823 + image size 0x7360), so writing through it
     corrupted the CRT's stream table - which is why miceInit's printf("\r") never returned.  The
     arrays are addressed directly here; the loop below rewrites every entry anyway. */
  _fmemset((void far *)StshPtrs, 0xFF, 0x440);
  _fmemset((void far *)StshSizes, 0, 0x220);
  for (file_id = 0; (int)file_id < 0x220; file_id = file_id + 1) {
    /* The name table is `char *StshNames[544]` in DGROUP:0x3832, and every entry points at a
       string in DGROUP with the original's segment (0x2410) in its high half.  The recovered
       form read the table through `(uint16_t *)(file_id * 4)`, i.e. DGROUP:0 - the CRT header -
       so all 544 names were garbage.  Taking the offset half and building a DS far pointer is
       the same translation the F_SCOPY call sites needed. */
    retStorage = (long *)open_wait_unlock_and_disk
                      ((char *)MK_FP(_DS,(uint16_t)StshNames[file_id]),0);
    if ((int)retStorage < 0) {
      szhi = 0;
      szlo = 0;
    }
    else {
      (*(uint16_t *)((uint8_t *)&(flen))) =(uint16_t) filelength(retStorage,(int)diArg);
      close((int)retStorage);
      szlo = (uint16_t)(long *)flen;
      szhi = (*(uint16_t *)((uint8_t *)&(flen) + 2));
    }
    *(uint16_t *)((uint8_t *)&StshSizes[file_id] + 2) = szhi;
    *(uint16_t *)(&StshSizes[file_id]) = szlo;
    /* StshPtrs lives in its own data segment (map: 61C9:0AA0), so these two clears must be far.
       The recovered form truncated the pointer with `(int)` and wrote at DS:0AA0+file_id*4,
       i.e. it zeroed 0x880 bytes of DGROUP (0x0AA0..0x1320) instead of the stash pointer
       array - a corruption that runs from the first iteration of the loop. */
    *(uint16_t far *)((char far *)&StshPtrs[file_id] + 2) = 0;
    *(uint16_t far *)((char far *)&StshPtrs[file_id]) = 0;
    (*(uint16_t *)((uint8_t *)&(flen) + 2)) = szhi;
  }
  /* 0521/052d: the results arrive in DX:AX and both halves are stored.  The recovered form took
     the high halves from `flen`, a local left over from the name loop, so the "is there upper
     memory?" test at 0539 read a stale 32-bit value. */
  FMXmsHandle = xms_init(diArg);
  FMEmsHandle = ems_init(diArg);
  if ((uint32_t *)FMXmsHandle != (uint32_t *)0x0 || (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) != 0) {
    if (((*(uint16_t *)((uint8_t *)&(StshSizes[0]) + 2)) <= (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2))) &&
       (((*(uint16_t *)((uint8_t *)&(StshSizes[0]) + 2)) < (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) ||
        ((uint32_t far *)StshSizes[0] < (uint32_t *)FMXmsHandle)))) {
      stshInit_scan((uint32_t)CONCAT22((*(uint16_t *)((uint8_t *)&(StshSizes[0]) + 2)),(uint32_t far *)StshSizes[0]));
      (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) = (*(uint16_t *)((uint8_t *)&(StshSizes[0]) + 2));
      (*(uint16_t *)((uint8_t *)&(FMXmsHandle))) =(uint16_t) (uint32_t far *)StshSizes[0];
    }
    fmReadIntoHimem((char *)StshNames[0],(*(uint16_t *)((uint8_t *)&(StshNames[0]) + 2)),0,0,'\0',
                    (uint16_t)(uint32_t *)FMXmsHandle,(*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)),0);
  }
  if ((((uint32_t *)FMEmsHandle == (uint32_t *)0x0 && (*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)) == 0) ||
      ((*(uint16_t *)((uint8_t *)&(StshSizes[0]) + 2)) < (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)))) ||
     (((*(uint16_t *)((uint8_t *)&(StshSizes[0]) + 2)) <= (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) &&
      ((uint32_t far *)StshSizes[0] <= (uint32_t *)FMXmsHandle)))) {
    if ((uint32_t *)FMEmsHandle != (uint32_t *)0x0 || (*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)) != 0) {
      ems_realloc(0);
    }
    (*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)) = 0;
    (*(uint16_t *)((uint8_t *)&(FMEmsHandle))) =(uint16_t) (uint32_t *)0x0;
  }
  else {
    retVal = (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) + (*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)) +
            (uint)CARRY2((uint)(uint32_t *)FMXmsHandle,(uint)(uint32_t *)FMEmsHandle);
    if (((*(uint16_t *)((uint8_t *)&(StshSizes[0]) + 2)) <= retVal) &&
       (((*(uint16_t *)((uint8_t *)&(StshSizes[0]) + 2)) < retVal ||
        ((uint32_t far *)StshSizes[0] <
         (uint32_t *)((int)(uint32_t *)FMXmsHandle + (int)(uint32_t *)FMEmsHandle))))) {
      (*(uint16_t *)((uint8_t *)&(FMEmsHandle))) = (uint16_t)((uint32_t *)((int)(uint32_t far *)StshSizes[0] - (int)(uint32_t *)FMXmsHandle))
      ;
      (*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)) =
           ((*(uint16_t *)((uint8_t *)&(StshSizes[0]) + 2)) - (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2))) -
           (uint)((uint32_t far *)StshSizes[0] < (uint32_t *)FMXmsHandle);
      ems_realloc((uint32_t)CONCAT22((*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)),(uint32_t *)FMEmsHandle));
    }
    fmReadIntoHimem((char *)StshNames[0],(*(uint16_t *)((uint8_t *)&(StshNames[0]) + 2)),(int)(uint32_t *)FMXmsHandle,
                    (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)),'\x01',(uint16_t)(uint32_t *)FMEmsHandle,(*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)),1);
  }
  return;
}


/* 474a:067b */

/* WARNING: Removing unreachable block (ram,0x00047b3c) */

void __cdecl16far stshSeek(uint16_t fid,long ofs)

{
  int siArg;
  
  if (fid == 0) {
    if (CONCAT22((*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)) + (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) +
                 (uint)CARRY2((uint)FMEmsHandle,(uint)FMXmsHandle),
                 (uint)FMEmsHandle + (uint)FMXmsHandle) <= (ulong)ofs) {
      lseek(StshHandles[0],(ulong)(*(uint16_t *)((uint8_t *)&(ofs) + 2)),siArg);
    }
  }
  else {
    lseek(*(int *)((char *)0x2420 + fid * 2),(ulong)(*(uint16_t *)((uint8_t *)&(ofs) + 2)),siArg);
  }
  *(uint near *)((int)&AgntAnms[0x53].maxDx + 1 + fid * 4) = (*(uint16_t *)((uint8_t *)&(ofs) + 2));
  *(uint16_t near *)((int)&AgntAnms[0x53].y + 1 + fid * 4) = (uint16_t)ofs;
  return;
}



/* 474a:06fe */

uint32_t * __cdecl16far stshTell(uint32_t *retStorage,uint16_t file_id)

{
  return (uint32_t *)*(uint16_t near *)((int)&AgntAnms[0x53].y + 1 + (int)retStorage * 4);
}



/* 474a:0718 */

void __cdecl16far stshFree(far_t handle)

{
  uint16_t savedDS;

  /* The runtime's far-heap free must not disturb DS: in the large model every other function assumes
     DS = DGROUP for its globals.  Measured: `stshAlloc(0xC000)` in fmReadIntoHimem is followed by this
     release, and the next stshAlloc (init_grayscale_palette's 0x100 palette buffer) then entered with
     DS = 0x7219 - a heap block segment - instead of DGROUP 0x2017.  sbrk inside farmalloc reads its heap
     variables DS-relative, so it computed `new = 0x110` instead of the real break, failed its
     `new < __heapbase` test, and farmalloc returned 0, which sent fmOutOfMemory down stExit(0x14).
     Saving and restoring DS here keeps the caller's invariant; with it the palette allocation succeeds
     and init_game proceeds past call #18. */
  asm { mov savedDS, ds };
  if ((handle.seg != StshBuf.seg) || (handle.ofs != StshBuf.ofs)) {
    if (HeapReady == '\0') {
      farfree(handle.ofs,handle.seg);
    }
    else {
      ovr_heapFree(handle);
    }
  }
  asm { mov ds, savedDS };
  return;
}



/* 474a:075a */
void * __cdecl16far stshAlloc(uint32_t nbytes)

{
  uint oomRes;               /* fmOutOfMemory's result */
  uint16_t ofs_00;
  uint32_t r;
  uint16_t ofs;
  uint16_t seg;
  
  if (nbytes == 0xfa0f) {
    if (StshBuf.ofs == 0 && StshBuf.seg == 0) {
      /* farmalloc returns a far pointer in DX:AX; the recovered form kept only its low word for
         `r` and then read the high word from `r`, which was never written - so StshBuf became
         <garbage>:0000 (measured 2D27:0000, i.e. inside the load image) and every write to the
         64 KB stash buffer landed on the running program.  Both halves are captured here. */
      far_t *blk;
      blk = farmalloc((far_t *)0xfa0f,(ulong)ofs << 0x10);
      StshBuf.ofs = ST_OFF(blk);
      StshBuf.seg = ST_SEG(blk);
    }
    /* 0x078b..0x0792: the result is DX:AX = StshBuf.seg:StshBuf.ofs, i.e. BOTH halves, whether
       the buffer was just allocated or had been allocated earlier.  The recovered form only ever
       wrote the low word, so a second stshAlloc(0xfa0f) returned a pointer whose segment came
       from an uninitialised local. */
    r = ((uint32_t)StshBuf.seg << 16) | StshBuf.ofs;
  }
  else {
    ovr_fmFreeAudio(0);
    if (nbytes == 0) {
                    /* WARNING: Subroutine does not return */
      ovr_stExit(0x1c);
    }
    do {
      if (HeapReady == '\0') {
        /* 0x07d4..0x07e5: the far pointer comes back in DX:AX and both halves are kept; the
           recovered form read the segment from `r`, which had not been written yet. */
        far_t *blk;
        blk = farmalloc((far_t *)nbytes,CONCAT22(ofs,(*(uint16_t *)((uint8_t *)&(nbytes) + 2))));
        ofs = ST_OFF(blk);
        ofs_00 = ST_SEG(blk);
      }
      else {
        ofs = (uint16_t)ovr_heapAlloc((uint32_t *)(far_t far *)nbytes,CONCAT22(ofs,(*(uint16_t *)((uint8_t *)&(nbytes) + 2))));
        ofs_00 = (*(uint16_t *)((uint8_t *)&(r) + 2));
      }
      (*(uint16_t *)((uint8_t *)&(r) + 2)) = ofs_00;
      if ((ofs == 0 && ofs_00 == 0) && (oomRes = fmOutOfMemory(nbytes), (oomRes & 0xff) == 0)) {
        return (void *)0x0;
      }
    } while (ofs == 0 && ofs_00 == 0);
    {
      /* 474A:0812..0820 ends with `push [bp-2] / push [bp-4] / lcall mkp` and returns DX:AX in full.
         The recovered form kept only mkp's low word and rebuilt the high word from the raw farmalloc
         segment, which is wrong whenever the block's offset is >= 16: mkp moves `ofs >> 4` into the
         segment.  Using the prototyped mkp keeps both halves. */
      uint32_t norm = (uint32_t)mkp((uint32_t *)MK_FP(ofs_00,ofs),0,0);
      r = norm;
    }
  }
  return (far_t far *)r;
}


/* 474a:0822 */
uint8_t * __cdecl16far stshRealloc(uint32_t oldblock,uint32_t nbytes)

{
  uint8_t newBlock;
  undefined1 extraout_AH;
  uint oomFlag;
  int dxVal;              /* the value the image carries in DX */
  int segWord;              /* the segment left in DX after each alloc attempt */
  uint32_t r;
  
  if (oldblock == 0) {
    (*(uint16_t *)((uint8_t *)&(r))) =(uint16_t) stshAlloc(nbytes);
  }
  else {
    ovr_fmFreeAudio(0);
    if (nbytes == 0) {
                    /* WARNING: Subroutine does not return */
      ovr_stExit(0x13);
    }
    do {
      if (HeapReady == '\0') {
        newBlock = farrealloc(oldblock,nbytes);
        (*(uint16_t *)((uint8_t *)&(r))) =(uint16_t) (long *)CONCAT11(extraout_AH,newBlock);
        segWord = dxVal;
      }
      else {
        (*(uint16_t *)((uint8_t *)&(r))) = ovr_heapRealloc((long *)oldblock,CONCAT22((uint16_t)nbytes,(*(uint16_t *)((uint8_t *)&(oldblock) + 2))),
                                  CONCAT22((long *)r,(*(uint16_t *)((uint8_t *)&(nbytes) + 2))));
        segWord = dxVal;
      }
      dxVal = segWord;
      if (((long *)r == (long *)0x0 && segWord == 0) &&
         (oomFlag = fmOutOfMemory(nbytes), (oomFlag & 0xff) == 0)) {
        return (uint8_t *)0x0;
      }
    } while ((long *)r == (long *)0x0 && segWord == 0);
  }
  return (uint8_t *)(long *)r;
}


/* 474a:08d1 */

far_t * __cdecl16far fmMalloc(far_t *retStorage,uint32_t nbytes)

{
  /* 474A:08D1..0952.  The original has ONE parameter - the byte count - read as [bp+6]/[bp+8]:

         08D7 push 0 / lcall fmFreeAudio
         08E1 mov ax,[bp+6] / or ax,[bp+8] / jne 08f3        ; size == 0 -> stExit(0x1c)
         08F8 cmp byte ptr es:[0x61b0],0                     ; HeapReady
         0900 push [bp+8] / push [bp+6] / lcall heapMalloc
         0916 push [bp+8] / push [bp+6] / lcall farmalloc    ; otherwise the CRT allocator
         092A mov ax,[bp-4] / or ax,[bp-2] / jne 0943        ; got a block -> return DX:AX
         0934 call fmMallocRecover / 0939 or ax,ax / jne 0943 ; recovered -> retry
         093D xor dx,dx / xor ax,ax                           ; else return 0
         0943 .. je 08f3                                      ; still 0 -> retry

     The recovered form kept the shifted prototype's SECOND parameter as the size and initialised the
     retry state from an uninitialised `argPack`, so the allocator was asked for a garbage length and
     the retry loop never terminated - measured as the hang that stops init_grayscale_palette.

     Note the argument shape: this tree's recovered prototypes put a spurious far-pointer first
     parameter ahead of the real one, so the ORIGINAL size lives in the first word pair.  Each
     call below therefore passes the size in both positions; the CRT/target only reads the first. */
  uint32_t size = (uint32_t)retStorage;
  far_t *blk;

  fmFreeAudio(0);
  if (size == 0) {
                    /* WARNING: Subroutine does not return */
    stExit(0x1c);
  }
  for (;;) {
    if (HeapReady != '\0') {
      blk = heapMalloc((far_t *)(uint32_t)size,(uint32_t)size);
    }
    else {
      blk = farmalloc((far_t *)(uint32_t)size,(uint32_t)size);
    }
    if (blk != (far_t *)0) {
      break;
    }
    if (fmMallocRecover() == 0) {
      return (far_t *)0;
    }
  }
  return blk;
}



/* 474a:0953 */

/* vsprintfs string into a ring buffer */

char * __cdecl16far fmVsprintf(char *fmt,char *arg)

{
  uint8_t *allocPtr;
  char *copyPtr;
  int lenHi;
  uint ringIdx;
  uint8_t *src;
  static char buf[64];   /* DGROUP-backed formatting buffer */
  int16_t vlen;
  char **ap;
  
  FMRingIndex = FMRingIndex + 1 & 7;
  ap = &arg;
  vlen = vsprintf(buf,fmt,(uint16_t)ap);
  src = (uint8_t *)buf;
  lenHi = vlen + 1 >> 0xf;
  allocPtr = stshRealloc(CONCAT22(*(uint16_t near *)((int)&FMRingBuf[0].seg + (uint)FMRingIndex * 4),
                                ((far_t *)FMRingBuf + FMRingIndex)->ofs),(long)(vlen + 1));
                    /* Copy sprintfed string to dst */
  copyPtr = strcpy((char *)CONCAT22(lenHi,allocPtr),(char *)src);
  ringIdx = (uint)FMRingIndex;
  *(int near *)((int)&FMRingBuf[0].seg + ringIdx * 4) = lenHi;
  ((far_t *)FMRingBuf + ringIdx)->ofs = (uint16_t)copyPtr;
  return (char *)((far_t *)FMRingBuf + FMRingIndex)->ofs;
}



/* 474a:09df */

char * __cdecl16far stsprintf(char *buf,char *fmt,char *arg1,...)

{
  vsprintf((char *)CONCAT22((char *)fmt,buf),(char *)CONCAT22((char *)arg1,(*(uint16_t *)((uint8_t *)&(fmt) + 2))),(int)&arg1 + 2
          );
  return buf;
}



/* 474a:0a10 */

void __cdecl16far clean_ring_buffer(void)

{
  far_t handle;
  uint8_t i;
  
  for (i = 0x0; i < 8; i = i + 0x1) {
    if (((far_t *)FMRingBuf + i)->ofs != 0 || *(int near *)((int)&FMRingBuf[0].seg + (uint)i * 4) != 0) {
      handle.seg = *(uint16_t near *)((int)&FMRingBuf[0].seg + (uint)i * 4);
      handle.ofs = ((far_t *)FMRingBuf + i)->ofs;
      stshFree(handle);
    }
    *(uint16_t near *)((int)&FMRingBuf[0].seg + (uint)i * 4) = 0;
    ((far_t *)FMRingBuf + i)->ofs = 0;
  }
  return;
}



/* 474a:0a6a */

void __cdecl16far initStshTables(void)

{
  uint16_t i;
  
  /* see stshInit: 0x1ef4 is the original's runtime segment and points into our image here */
  _fmemset((void far *)StshSizes, 0, 0x220);
  for (i = 0; (int)i < 0x220; i = i + 1) {
    *(uint16_t *)((uint8_t *)&StshSizes[i] + 2) = 0x7fff;
    *(uint16_t *)(&StshSizes[i]) = 0xffff;
  }
  return;
}



/* 474a:0aa7 */
uint32_t * __cdecl16far stshFilesize(uint32_t *retStorage,uint16_t file_id)

{
  long *retStorage2;
  uint32_t size;
  uint16_t idx;
  int diArg;

  /* The image passes the resource index in the low word of the slot the export typed `uint32_t *`.
     StshNames / StshSizes are DGROUP arrays, so their entries must be reached with NEAR pointers: the
     recovered form dereferenced an integer as a plain pointer, and in the large model that is a FAR
     pointer built with `cdq / mov es,dx` - a read or write at 0000:xxxx (or FFFF:xxxx).  The wild
     stride-4 fill that overwrote the resident code at linear 0x89a5 came from here; the value it
     stored (`dxSeg`, the DX register artefact) was the size's high word. */
  idx = (uint16_t)(int)retStorage;
  if ((*(uint16_t near *)(idx * 4 + 0xaa2) == 0x7fff) &&
     (*(uint16_t near *)(idx * 4 + 0xaa0) == 0xffff)) {
    retStorage2 =
         (long *)open_wait_unlock_and_disk
                           ((char *)*(uint16_t near *)(idx * 4),
                            *(uint16_t near *)(idx * 4 + 2));
    size = (uint32_t)filelength(retStorage2,diArg);
    *(uint16_t near *)(idx * 4 + 0xaa0) = (uint16_t)size;
    *(uint16_t near *)(idx * 4 + 0xaa2) = (uint16_t)(size >> 16);
    close((int)retStorage2);
    return (uint32_t *)size;
  }
  return (uint32_t *)((uint32_t)*(uint16_t near *)(idx * 4 + 0xaa0) |
                      ((uint32_t)*(uint16_t near *)(idx * 4 + 0xaa2) << 16));
}


/* 474a:0b26 */

uint16_t __cdecl16far randBelow(uint16_t n,uint16_t arg2)

{
  uint8_t rnd;
  
  rnd = rand8();
  return rnd * n >> 8;
}



/* 474a:0b38 */

int __cdecl16far creat_wait_unlock_and_disk(char *path,uint16_t arg2)

{
  /* The decompiled form used a phantom stack parameter as the path and an
     uninitialised register as the create attribute.  Same shape as creat_wait_unlock
     in ovc31_config.c, whose near-path form is verified to work. */
  uint16_t handle;
  uint16_t ioerr;

  (void)arg2;
  do {
    ioErrorHndlrInstall();
    handle = _creat(path,0);
    ioerr = ioErrorHndlrUninstall();
    if (handle != 0xffff) {
      return handle;
    }
  } while ((ioerr == 0x20) || (ioerr == 0x37));
  return -1;
}



/* 474a:0b70 */

int __cdecl16far open_wait_unlock_and_disk(char *filename,uint16_t arg2)

{
  /* The decompiled form built the path as CONCAT22(phantomParam, filename), i.e. a
     far pointer whose segment was never supplied. */
  uint16_t handle;
  uint16_t ioerr;

  (void)arg2;
  do {
    ioErrorHndlrInstall();
    handle = _open(filename,0x41);
    ioerr = ioErrorHndlrUninstall();
    if (handle != 0xffff) {
      return handle;
    }
  } while ((ioerr == 0x20) || (ioerr == 0x37));
  return -1;
}



/* 474a:0ba8 */

void __cdecl16far
fmReadIntoHimem(char *filename,uint16_t filenameSeg,int skipLo,int skipHi,char useEms,uint16_t limitLo,uint16_t limitHi,uint16_t arg8)

{
  long *retStorage;
  long *plVar1;
  uint dxVal;             /* the value the image carries in DX */
  uint diArg;               /* the value the image leaves in DI */
  bool borrow;              /* the skip subtracted out of the low word */
  bool carry;               /* the carry out of the destination offset add */
  far_t handle;
  uint dstOfs;              /* the destination offset accumulator */
  uint16_t dstSeg;          /* the destination segment accumulator */
  long *plStack_a;
  uint remainHi;            /* the high word of the bytes still to copy */
  void *pvStack_6;
  long *plStack_4;
  int n;                    /* read()'s result: bytes actually transferred */
  uint chunk;               /* bytes requested in this pass, at most 0xc000 */
  
  retStorage = (long *)open_wait_unlock_and_disk(filename,0);
  if (-1 < (int)retStorage) {
    plStack_a = filelength(retStorage,diArg);
    remainHi = dxVal;
    if (skipLo != 0 || skipHi != 0) {
      lseek((int)retStorage,(ulong)(uint)skipHi,diArg);
      borrow = plStack_a < (uint)skipLo;
      plStack_a = (long *)((int)plStack_a - skipLo);
      remainHi = (dxVal - skipHi) - (uint)borrow;
    }
    if ((limitHi <= remainHi) && ((remainHi != limitHi || (limitLo < plStack_a)))) {
      remainHi = limitHi;
      plStack_a = (long *)limitLo;
    }
    plStack_4 = plStack_a;
    if (((int)remainHi < 0) || (((int)remainHi < 1 && (plStack_a < (long *)0xc001)))) {
      pvStack_6 = stshAlloc((uint32_t)CONCAT22(remainHi,plStack_a));
    }
    else {
      pvStack_6 = stshAlloc(0xc000);
    }
    dstSeg = 0;
    dstOfs = 0;
    for (; plStack_a != (long *)0x0 || remainHi != 0;
        plStack_a = (long *)((int)plStack_a - n)) {
      /* The chunk length and the read() result were the same variable in the recovered form, and the
         read buffer was built as CONCAT22(chunk, position) - a far pointer whose segment was the
         chunk length - while its count was the leftover DI.  The original reads the chunk into the
         buffer stshAlloc just returned (pvStack_6) with the chunk length, then copies the bytes that
         actually arrived to XMS/EMS.  Reading into MK_FP(chunk,position) wrote over segment 0 (the
         interrupt vector table and BIOS data area). */
      chunk = (uint)plStack_a;
      if ((-1 < (int)remainHi) && ((0 < (int)remainHi || ((long *)0xc000 < plStack_a)))) {
        chunk = 0xc000;
      }
      n = read((int)retStorage,pvStack_6,chunk);
      if ((n == 0) || (n == -1)) break;
      if (useEms == '\0') {
        xms_copyToBlock(dstOfs,dstSeg,(int)pvStack_6,ST_SEG(pvStack_6),(uint)n,0);
      }
      else {
        ems_memmove2(dstOfs,dstSeg,(uint16_t)pvStack_6,ST_SEG(pvStack_6),(uint16_t)n,0);
      }
      carry = CARRY2(dstOfs,(uint)n);
      dstOfs = dstOfs + n;
      dstSeg = dstSeg + carry;
      remainHi = remainHi - ((uint)plStack_a < (uint)n);
    }
    close((int)retStorage);
    /* The original frees the staging buffer it allocated, not the byte count
       (474a:0CE7..0CF1):

           push word ptr [bp - 2]        ; segment of the staging buffer
           push word ptr [bp - 4]        ; its offset
           push cs / call 0x718          ; stshFree

       The recovered form assigned `handle.seg = (uint16_t)plStack_4`, i.e. the low word of the
       remaining byte count, so stshFree -> the runtime free() received a deranged pointer
       (measured: ofs=0x0004, seg=0x3FC5).  free() then walked a bogus block and returned into that
       same value, which is where the misaligned `add bp,cx` at 0x3FC5 destroyed BP. */
    handle.ofs = ST_OFF(pvStack_6);
    handle.seg = ST_SEG(pvStack_6);
    stshFree(handle);
  }
  return;
}



/* 474a:0cf8 */

stg_tmp_t * __cdecl16far stshLoadGfx(far_t handle)

{
  uint8_t far *h;
  uint32_t norm;
  uint32_t head;
  uint32_t prev;
  uint32_t next;
  far_t buf;
  uint16_t sizeLo;
  uint16_t sizeHi;
  uint16_t fileLo;
  uint16_t fileHi;
  uint16_t headSeg;
  uint16_t headOfs;

  /* 474A:0CF8..0E9A.  The original normalises the handle with mkp and then addresses the record with
     `les bx,ptr [bp+6]`, i.e. ES = the record's own segment:

         0CFE push [bp+8] / push [bp+6] / lcall mkp
         0D0C mov [bp+8],dx / 0D0F mov [bp+6],ax        ; handle = mkp(handle)
         0D12 les bx,[bp+6] / 0D15 cmp byte ptr es:[bx],0
         0D19 je 0d24                                   ; already used -> return the handle
         0D29 push Stsh_2410_47f6 / lcall mkp
         0D3B cmp dx,[bp+8] / 0D40 cmp ax,[bp+6]        ; == head?
         0D48 mov ax,es:[bx+0xf] / mov dx,es:[bx+0xd]   ; next = es:[bx+0xd..0xf]
         0D59 mov ax,es:[bx+0xb] / mov dx,es:[bx+9]     ; prev = es:[bx+9..0xb]
         0D72..0D98 prev->next = next / next->prev = prev
         0D9E..0DAE (no next) the stash head/pointer record = prev
         0DB3..0E05 head->prev = this / this->next = 0 / this->prev = head (was Stsh_2410_47f6)
         0E0A..0E8B if (buf == 0) { buf = fmMalloc(size); stshSeek(fileOfs); stshRead(buf,size); }
         0E8E mov dx,es:[bx+0x13] / mov ax,es:[bx+0x11] ; return buf

     The recovered form built `((stg_tmp_t *)handle.ofs)->cmap` - a NEAR pointer from the offset alone -
     so the "used" byte and every list word were read and written through segment 0 (the interrupt
     vector table).  That is what hung `init_grayscale_palette` inside the palette load. */
  norm = (uint32_t)mkp((uint32_t *)MK_FP(handle.seg,handle.ofs),0,0);
  handle.ofs = (uint16_t)norm;
  handle.seg = (uint16_t)(norm >> 16);
  h = (uint8_t far *)MK_FP(handle.seg,handle.ofs);
  if (*h != 0) {
    return (stg_tmp_t *)h;
  }
  head = (uint32_t)mkp((uint32_t *)MK_FP(Stsh_2410_47f6.seg,Stsh_2410_47f6.ofs),0,0);
  headOfs = (uint16_t)head;
  headSeg = (uint16_t)(head >> 16);
  if ((headSeg != handle.seg) || (headOfs != handle.ofs)) {
    next = (uint32_t)MK_FP(*(uint16_t far *)(h + 0xf),*(uint16_t far *)(h + 0xd));
    prev = (uint32_t)MK_FP(*(uint16_t far *)(h + 0xb),*(uint16_t far *)(h + 9));
    if ((uint16_t)prev != 0 || (uint16_t)(prev >> 16) != 0) {
      *(uint16_t far *)((uint8_t far *)MK_FP((uint16_t)(prev >> 16),(uint16_t)prev) + 0xf) =
           (uint16_t)(next >> 16);
      *(uint16_t far *)((uint8_t far *)MK_FP((uint16_t)(prev >> 16),(uint16_t)prev) + 0xd) =
           (uint16_t)next;
    }
    if ((uint16_t)next != 0 || (uint16_t)(next >> 16) != 0) {
      *(uint16_t far *)((uint8_t far *)MK_FP((uint16_t)(next >> 16),(uint16_t)next) + 0xb) =
           (uint16_t)(prev >> 16);
      *(uint16_t far *)((uint8_t far *)MK_FP((uint16_t)(next >> 16),(uint16_t)next) + 9) =
           (uint16_t)prev;
    }
    else {
      StshCtPtr2.seg = (uint16_t)(prev >> 16);
      StshCtPtr2.ofs = (uint16_t)prev;
    }
  }
  *(uint16_t far *)(h + 0xf) = Stsh_2410_47f6.seg;
  *(uint16_t far *)(h + 0xd) = Stsh_2410_47f6.ofs;
  *(uint16_t far *)(h + 0xb) = 0;
  *(uint16_t far *)(h + 9) = 0;
  *(uint16_t far *)((uint8_t far *)MK_FP(Stsh_2410_47f6.seg,Stsh_2410_47f6.ofs) + 0xb) = handle.seg;
  *(uint16_t far *)((uint8_t far *)MK_FP(Stsh_2410_47f6.seg,Stsh_2410_47f6.ofs) + 9) = handle.ofs;
  Stsh_2410_47f6.seg = handle.seg;
  Stsh_2410_47f6.ofs = handle.ofs;
  if ((*(uint16_t far *)(h + 0x11) == 0) && (*(uint16_t far *)(h + 0x13) == 0)) {
    sizeHi = *(uint16_t far *)(h + 7);
    sizeLo = *(uint16_t far *)(h + 5);
    buf.ofs = 0;
    buf.seg = 0;
    {
      /* fmMalloc's one real parameter is the byte count in the first word pair (see its body). */
      far_t *alloced = fmMalloc((far_t *)(uint32_t)CONCAT22(sizeHi,sizeLo),
                                CONCAT22(sizeHi,sizeLo));
      buf.ofs = (uint16_t)alloced;
      buf.seg = (uint16_t)((uint32_t)alloced >> 16);
    }
    *(uint16_t far *)(h + 0x13) = buf.seg;
    *(uint16_t far *)(h + 0x11) = buf.ofs;
    if ((*(uint16_t far *)(h + 0x11) == 0) && (*(uint16_t far *)(h + 0x13) == 0)) {
                    /* WARNING: Subroutine does not return */
      ovr_stExit(0x47);
    }
    fileHi = *(uint16_t far *)(h + 3);
    fileLo = *(uint16_t far *)(h + 1);
    stshSeek(StshStrongDatHnd,CONCAT22(fileHi,fileLo));
    stshRead(StshStrongDatHnd,
             (void far *)MK_FP(*(uint16_t far *)(h + 0x13),*(uint16_t far *)(h + 0x11)),
             CONCAT22(*(uint16_t far *)(h + 7),*(uint16_t far *)(h + 5)));
  }
  return (stg_tmp_t *)MK_FP(*(uint16_t far *)(h + 0x13),*(uint16_t far *)(h + 0x11));
}



/* 474a:0e9b */
undefined1 * __cdecl16far stash_loadFromStrongDat(far_t entry)

{
  int recWord0F;
  int recWord0D;
  bool wrote;               /* set when a record or a copy was written */
  far_t far *pfVar4;
  far_t far *pfVar5;
  uint16_t dxSeg;           /* the segment the image holds in DX at entry */
  uint16_t dstSeg;          /* the destination segment, from DX */
  uint16_t entrySeg8;       /* entry[+8]'s segment half */
  uint16_t ctSeg;           /* StshCtPtr2.seg */
  uint16_t blkOfs;          /* Stsh_2410_47f6.ofs */
  uint16_t dstSeg2;         /* the same destination segment, second copy */
  uint16_t entryOfs8;       /* entry[+8]'s offset half */
  uint16_t ctOfs;           /* StshCtPtr2.ofs */
  undefined1 segHiByte;     /* the high byte of the destination segment */
  undefined1 bkHiByte;      /* the high byte of the block pointer */
  
  entry.ofs = (uint16_t)ovr_mkp((uint32_t *)entry.ofs,entry.seg);
  entry.seg = dxSeg;
  pfVar4 = (far_t far *)entry.ofs;
  if (*(char *)MK_FP(entry.seg, entry.ofs) == '\0') {
    dstSeg = dxSeg;
    pfVar4 = fmMalloc((far_t *)*(uint16_t *)((int)&((far_t *)(entry.ofs + 4))->ofs + 1),
                      CONCAT13(bkHiByte,
                               CONCAT12(segHiByte,
                                        *(uint16_t *)((int)&((far_t far *)(entry.ofs + 4))->seg + 1)))
                     );
    if (pfVar4 == (far_t far *)0x0 && dstSeg == 0) {
      pfVar4 = (far_t far *)0x0;
    }
    else {
      if (*(int *)((int)&((far_t far *)(entry.ofs + 0x10))->ofs + 1) == 0 &&
          *(int *)((int)&((far_t far *)(entry.ofs + 0x10))->seg + 1) == 0) {
        dstSeg2 = dstSeg;
        stshSeek(StshStrongDatHnd,
                 CONCAT22(*(uint16_t *)((int)&((far_t far *)entry.ofs)->seg + 1),
                          *(uint16_t *)((int)&((far_t far *)entry.ofs)->ofs + 1)));
        /* TODO: 474a:0dxx - destination/count still to be recovered */
        stshRead(StshStrongDatHnd,(void far *)0,0);
        pfVar5 = ovr_heapMalloc((far_t far *)*(uint16_t *)((int)&((far_t far *)(entry.ofs + 4))->ofs + 1),
                                CONCAT13(bkHiByte,
                                         CONCAT12(segHiByte,
                                                  *(uint16_t *)
                                                   ((int)&((far_t far *)(entry.ofs + 4))->seg + 1))));
        *(uint16_t *)((int)&((far_t far *)(entry.ofs + 0x10))->seg + 1) = dstSeg2;
        *(uint16_t *)((int)&((far_t far *)(entry.ofs + 0x10))->ofs + 1) =(uint16_t) pfVar5;
        if (*(int *)((int)&((far_t far *)(entry.ofs + 0x10))->ofs + 1) == 0 &&
            *(int *)((int)&((far_t far *)(entry.ofs + 0x10))->seg + 1) == 0) {
          wrote = false;
        }
        else {
          _fmemmove((char far *)MK_FP(*(uint16_t *)((int)&((far_t far *)(entry.ofs + 0x10))->seg + 1),
                                  (char *)*(uint16_t *)
                                           ((int)&((far_t far *)(entry.ofs + 0x10))->ofs + 1)),
                 (char far *)MK_FP(dstSeg,pfVar4),*(word *)((int)&((far_t far *)(entry.ofs + 4))->ofs + 1)
                );
          wrote = true;
        }
      }
      else {
        _fmemmove((char far *)MK_FP(dstSeg,pfVar4),
               (char far *)MK_FP(*(uint16_t *)((int)&((far_t far *)(entry.ofs + 0x10))->seg + 1),
                                (char *)*(uint16_t *)
                                         ((int)&((far_t far *)(entry.ofs + 0x10))->ofs + 1)),
               *(word *)((int)&((far_t far *)(entry.ofs + 4))->ofs + 1));
        wrote = true;
        dstSeg2 = dstSeg;
      }
      if (wrote) {
        pfVar5 = (far_t far *)ovr_mkp((uint32_t *)Stsh_2410_47f6.ofs,Stsh_2410_47f6.seg);
        if ((dstSeg2 != dxSeg) || (pfVar5 != (far_t far *)entry.ofs)) {
          recWord0F = *(int *)((int)&((far_t far *)(entry.ofs + 0xc))->seg + 1);
          recWord0D = *(int *)((int)&((far_t far *)(entry.ofs + 0xc))->ofs + 1);
          entrySeg8 = *(uint16_t *)((int)&((far_t far *)(entry.ofs + 8))->seg + 1);
          entryOfs8 = *(uint16_t *)((int)&((far_t far *)(entry.ofs + 8))->ofs + 1);
          if (entryOfs8 != 0 || entrySeg8 != 0) {
            *(int *)(entryOfs8 + 0xf) = recWord0F;
            *(int *)(entryOfs8 + 0xd) = recWord0D;
          }
          if (recWord0D != 0 || recWord0F != 0) {
            *(uint16_t *)(recWord0D + 0xb) = entrySeg8;
            *(uint16_t *)(recWord0D + 9) = entryOfs8;
            ctOfs = StshCtPtr2.ofs;
            ctSeg = StshCtPtr2.seg;
          }
          StshCtPtr2.seg = ctSeg;
          StshCtPtr2.ofs = ctOfs;
          blkOfs = Stsh_2410_47f6.ofs;
          *(uint16_t *)((int)&((far_t far *)(entry.ofs + 0xc))->seg + 1) = Stsh_2410_47f6.seg;
          *(uint16_t *)((int)&((far_t far *)(entry.ofs + 0xc))->ofs + 1) = blkOfs;
          *(uint16_t *)((int)&((far_t far *)(entry.ofs + 8))->seg + 1) = 0;
          *(uint16_t *)((int)&((far_t far *)(entry.ofs + 8))->ofs + 1) = 0;
          *(uint16_t far *)((uint8_t far *)MK_FP(Stsh_2410_47f6.seg, Stsh_2410_47f6.ofs) +  0xb) = dxSeg;
          *(uint16_t far *)((uint8_t far *)MK_FP(Stsh_2410_47f6.seg, Stsh_2410_47f6.ofs) +  9) = entry.ofs;
          Stsh_2410_47f6.seg = dxSeg;
          Stsh_2410_47f6.ofs = entry.ofs;
        }
      }
    }
  }
  return (undefined1 *)pfVar4;
}


/* 474a:10ac */

/* [R4] calls ovr_stExit */

stg_tmp_t * __cdecl16far stash_copyPalette(stg_tmp_t *gfxListOfs,uint16_t arg2,uint16_t arg3)

{
  uint i;                   /* 0 .. countArg, the palette entry copied */
  uint16_t listSeg;         /* the segment of the graphic list */
  byte countArg;            /* how many palette entries to copy */
  far_t handle;
  
  if (gfxListOfs == (stg_tmp_t *)0x0 && listSeg == 0) {
                    /* WARNING: Subroutine does not return */
    ovr_stExit(0xb);
  }
  if (gfxListOfs->cmap[0] == 0x0) {
    handle.seg = listSeg;
    handle.ofs = (uint16_t)(gfxListOfs->cmap + (uint)countArg * 0x15);
    gfxListOfs = stshLoadGfx(handle);
  }
  else {
    i = 0;
    while( true ) {
      if (countArg <= i) break;
      if (gfxListOfs == (stg_tmp_t *)0x0 && listSeg == 0) {
                    /* WARNING: Subroutine does not return */
        ovr_stExit(0xb);
      }
      i = i + 1;
      gfxListOfs = (stg_tmp_t *)
                    CONCAT22(*(uint16_t *)(gfxListOfs->cmap + 3),
                             *(stg_tmp_t **)(gfxListOfs->cmap + 1));
    }
    if (gfxListOfs == (stg_tmp_t *)0x0 && listSeg == 0) {
                    /* WARNING: Subroutine does not return */
      ovr_stExit(0xb);
    }
  }
  return gfxListOfs;
}



/* 474a:1133 */

void __cdecl16far fmRewindHeapPtr(void)

{
  uint16_t *segPtr;
  uint16_t nodeOfs;
  uint16_t nodeSeg;
  
  HeapPtr = 0xffff;
  nodeSeg = StshCtPtr2.seg;
  nodeOfs = StshCtPtr2.ofs;
  while (nodeOfs != 0 || nodeSeg != 0) {
    if ((*(int *)(nodeOfs + 0x11) != 0 || *(int *)(nodeOfs + 0x13) != 0) &&
       (*(uint *)(nodeOfs + 0x13) < HeapPtr)) {
      HeapPtr = *(uint *)(nodeOfs + 0x13);
    }
    segPtr = (uint16_t *)(nodeOfs + 0xb);
    nodeOfs = *(uint16_t *)(nodeOfs + 9);
    nodeSeg = *segPtr;
  }
  return;
}



/* 474a:1196 */

int __cdecl16far fmMallocRecover(void)

{
  uint8_t far *node;
  uint8_t far *segPtr;
  bool freed;
  undefined1 extraout_AH;
  undefined1 extraout_AH_00;
  far_t handle;
  uint16_t curSeg;
  uint16_t curOfs;
  uint16_t handleSeg;
  int result;
  undefined1 retHi;

  freed = ovr_fmFreeAudio(0);
  if (freed) {
    result = CONCAT11(extraout_AH,1);
  }
  else {
    curSeg = StshCtPtr2.seg;
    curOfs = StshCtPtr2.ofs;
    while (curOfs != 0 || curSeg != 0) {
      node = (uint8_t far *)MK_FP(curSeg,curOfs);
      if (*(uint16_t far *)(node + 0x11) != 0 || *(uint16_t far *)(node + 0x13) != 0) {
        handle.seg = *(uint16_t far *)(node + 0x13);
        handle.ofs = *(uint16_t far *)(node + 0x11);
        stshFree(handle);
        handleSeg = *(uint16_t far *)(node + 0x13);
        *(uint16_t far *)(node + 0x13) = 0;
        *(uint16_t far *)(node + 0x11) = 0;
        retHi = 0x24;
        if (HeapPtr == handleSeg) {
          retHi = 0x24;
          fmRewindHeapPtr();
        }
        return CONCAT11(retHi,1);
      }
      segPtr = (uint8_t far *)(node + 0xb);
      curOfs = *(uint16_t far *)(node + 9);
      curSeg = *(uint16_t far *)segPtr;
    }
    freed = ovr_fmFreeAudio(1);
    if (freed) {
      result = CONCAT11(extraout_AH_00,1);
    }
    else {
      if (audioBusy == '\0') {
                    /* WARNING: Subroutine does not return */
        ovr_stExit(0x15);
      }
      result = (uint)extraout_AH_00 << 8;
    }
  }
  return result;
}



/* 474a:1254 */

void __cdecl16far fmFree(void)

{
  /* Re-derived: stops the audio, then walks the StshCtPtr2 chain.  Each node's handle at +0x11
     (offset) / +0x13 (segment) is freed and cleared, and when that segment equals the current
     HeapPtr the heap pointer is rewound.  Nodes link through +0x9 / +0xb. */
  uint16_t *nextSegPtr;
  int handleSeg;
  far_t handle;
  uint16_t cursorOfs;
  uint16_t cursorSeg;

  ovr_fmFreeAudio(1);
  cursorSeg = StshCtPtr2.seg;
  cursorOfs = StshCtPtr2.ofs;
  while (cursorOfs != 0 || cursorSeg != 0) {
    if ((*(int *)(cursorOfs + 0x11) != 0) || (*(int *)(cursorOfs + 0x13) != 0)) {
      handle.seg = *(uint16_t *)(cursorOfs + 0x13);
      handle.ofs = *(uint16_t *)(cursorOfs + 0x11);
      stshFree(handle);
      handleSeg = *(int *)(cursorOfs + 0x13);
      *(uint16_t *)(cursorOfs + 0x13) = 0;
      *(uint16_t *)(cursorOfs + 0x11) = 0;
      if (HeapPtr == handleSeg) {
        fmRewindHeapPtr();
      }
    }
    nextSegPtr = (uint16_t *)(cursorOfs + 0xb);
    cursorOfs = *(uint16_t *)(cursorOfs + 9);
    cursorSeg = *nextSegPtr;
  }
  return;
}



/* 474a:12dc */

uint16_t __cdecl16far fmOutOfMemory(uint32_t nbytes)

{
  uint32_t want;
  uint16_t needSeg;
  uint8_t freed;
  uint16_t bestVal;
  uint16_t bestSize;
  far_t node;
  far_t bestBlock;
  far_t victim;
  uint8_t far *rec;
  uint16_t bufOfs;
  uint16_t bufSeg;

  /* 474A:12DC..14BD.  Free cached stash blocks so a failed farmalloc can be retried.  The original:

         12E4 push 0 / lcall fmFreeAudio / 12EE or al,al / 12F2 mov al,1
         12F7 want = ((nbytes + 0x13) >> 4) + HeapPtr                     ; [bp-0xa]:[bp-0xc]
         131D di = (want > 0xffff) ? 0xffff : want.lo                     ; the "in the way" threshold
         1338 if (MUSHandle) and (MUSHandle.seg < want)  fmFreeAudio(1)
         135F if (DIGHandle) and (MUSHandle.seg < want)  fmFreeAudio(1)
         138B bestSize = 0xffff / HeapPtr = 0xffff / bestVal = 0xffff / freed = 0
         13A8 node = StshCtPtr2                                           ; the LRU tail
         13BA les bx,[bp-4]                      ; ES = the record's own segment
         13BD mov ax,es:[bx+0x11] / or ax,es:[bx+0x13] / je 1439          ; no buffer -> next
         13CA cmp word ptr es:[bx+0x13], di                               ; buffer below the threshold?
         13D3 push es:[bx+0x13] / push es:[bx+0x11] / call stshFree       ;   yes -> free it
         13E5 mov es:[bx+0x13],0 / mov es:[bx+0x11],0 / freed = 1
         13FA cmp word ptr es:[bx+0x13], si                               ; else track the best (highest
         1406 si = es:[bx+0x13] / bestBlock = node                        ;   segment below the threshold)
         1419 cmp ax,es:[0x9266] / jae 1439 / HeapPtr = ax                ; HeapPtr = min(HeapPtr, seg)
         1439 next = es:[bx+9..0xb]
         1455 if (freed) return 1
         145E if (bestVal == 0xffff) { if (fmFreeAudio(1)) return 1;
                                       if (!audioBusy) stExit(0x14); return 0; }
         148A stshFree(bestBlock.buf) / clear it / HeapPtr = bestSize
         14B8 return 1

     The recovered form read and wrote every record field through `*(uint16_t *)(nodeOfs + n)` - a NEAR
     pointer from the offset alone - so the whole LRU walk (and the "already free" clearing) addressed
     segment 0, and the buffers it "freed" were whatever the IVT contained.  Because nothing was ever
     really released, stshAlloc's retry loop (0810 `je 0x7b1`) could not terminate.  Every access now
     goes through MK_FP(node.seg, node.ofs). */
  if (fmFreeAudio(0) != 0) {
    return 1;
  }
  want = ((uint32_t)(nbytes + 0x13) >> 4) + (uint32_t)HeapPtr;
  needSeg = ((want >> 16) != 0) ? 0xffff : (uint16_t)want;
  if ((MUSHandle.ofs != 0) || (MUSHandle.seg != 0)) {
    if ((uint32_t)MUSHandle.seg < want) {
      fmFreeAudio(1);
    }
  }
  if ((DIGHandle.ofs != 0) || (DIGHandle.seg != 0)) {
    if ((uint32_t)MUSHandle.seg < want) {
      fmFreeAudio(1);
    }
  }
  bestSize = 0xffff;
  HeapPtr = 0xffff;
  bestVal = 0xffff;
  freed = 0;
  node.ofs = StshCtPtr2.ofs;
  node.seg = StshCtPtr2.seg;
  for (;;) {
    if ((node.ofs == 0) && (node.seg == 0)) {
      break;
    }
    rec = (uint8_t far *)MK_FP(node.seg,node.ofs);
    bufOfs = *(uint16_t far *)(rec + 0x11);
    bufSeg = *(uint16_t far *)(rec + 0x13);
    if ((bufOfs != 0) || (bufSeg != 0)) {
      if (bufSeg < needSeg) {
        victim.ofs = bufOfs;
        victim.seg = bufSeg;
        stshFree(victim);
        *(uint16_t far *)(rec + 0x13) = 0;
        *(uint16_t far *)(rec + 0x11) = 0;
        freed = 1;
      }
      else {
        if (bufSeg < bestVal) {
          bestSize = bestVal;
          bestVal = bufSeg;
          bestBlock.ofs = node.ofs;
          bestBlock.seg = node.seg;
        }
        if (bufSeg < HeapPtr) {
          HeapPtr = bufSeg;
        }
      }
    }
    node.ofs = *(uint16_t far *)(rec + 9);
    node.seg = *(uint16_t far *)(rec + 0xb);
  }
  if (freed == 0) {
    if (bestVal == 0xffff) {
      if (fmFreeAudio(1) != 0) {
        return 1;
      }
      if (audioBusy == '\0') {
                    /* WARNING: Subroutine does not return */
        stExit(0x14);
      }
      return 0;
    }
    rec = (uint8_t far *)MK_FP(bestBlock.seg,bestBlock.ofs);
    victim.ofs = *(uint16_t far *)(rec + 0x11);
    victim.seg = *(uint16_t far *)(rec + 0x13);
    stshFree(victim);
    *(uint16_t far *)(rec + 0x13) = 0;
    *(uint16_t far *)(rec + 0x11) = 0;
    HeapPtr = bestSize;
  }
  return 1;
}


