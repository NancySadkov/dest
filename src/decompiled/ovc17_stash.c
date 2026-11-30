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

/* WARNING: Variable defined which should be unmapped: dstOfs */
/* WARNING: Restarted to delay deadcode elimination for space: ram */
/* Returns number of remaining bytes */

uint __cdecl16far stshRead(void)

{
  uint *readLo;
  int *readHi;
  int fd;
  uint wantTotal;
  uint16_t srcEmsOfsHi;
  uint32_t *mkpRes;
  uint resHi;              /* the resource's +2 word in StshPtrs */
  uint sizeHi;             /* StshSizes[res]'s high word */
  uint sizeLo;             /* StshSizes[res]'s low word, the byte count */
  uint boundHi;            /* (FMXmsHandle - StshPtrs[0]) high word, clamped */
  uint boundHi2;           /* the same bound after the subtract */
  uint lenLo;              /* wantLo, handed to xms_copyFromBlock */
  uint usedHi;             /* the high word of FMXmsHandle + FMEmsHandle and the copies */
  uint usedHi2;            /* its value with the remaining budget added */
  uint usedHi3;            /* the same total before the final compare */
  uint chunkLo1;           /* chunkLo, the length for ems_memmove1 */
  uint oldReadLo;          /* *readLo before the advance */
  uint16_t rdsz;
  uint16_t readed;
  uint sizeHi2;            /* StshSizes[res]'s high word, the compat test */
  uint endHi;              /* wantHi + StshPtrs[res] + carry */
  uint stshOfs;            /* StshPtrs[0]'s offset half */
  uint16_t seg;
  uint16_t siArg;
  uint32_t *dstSeg;
  bool carry;
  int resIndex;
  uint32_t *dstHi;
  uint32_t *dstLo;
  uint wantLo;
  uint wantHi;
  uint srcHi;
  uint countLo;
  uint16_t chunkHiArg;     /* chunkHi, the high word of the XMS transfer */
  uint16_t segArg;         /* seg, the EMS segment for the move */
  uint16_t lenHi;
  uint32_t srcPtr;
  uint16_t dstOfs;
  uint8_t shiftCount;      /* the shift count LXURSH_at_ is given */
  uint leftLo;
  uint leftHi;
  uint chunkLo;
  uint16_t chunkHi;
  
  wantTotal = wantLo;
  srcPtr = CONCAT22(dstOfs,siArg);
  resHi = *(uint *)((int)(long far *)StshPtrs + resIndex * 4 + 2);
  sizeHi2 = *(uint *)((uint8_t *)&StshSizes[resIndex] + 2);
  if ((resHi < sizeHi2) ||
     ((resHi == sizeHi2 &&
      (*(uint *)((long far *)StshPtrs + resIndex) < *(uint *)(&StshSizes[resIndex]))))
     ) {
    endHi = wantHi + *(int *)((int)(long far *)StshPtrs + resIndex * 4 + 2) +
            (uint)CARRY2(wantLo,*(uint *)((long far *)StshPtrs + resIndex));
    sizeHi = *(uint *)((uint8_t *)&StshSizes[resIndex] + 2);
    if ((sizeHi <= endHi) &&
       ((sizeHi < endHi ||
        (*(uint *)(&StshSizes[resIndex]) <
         wantLo + *(uint *)((long far *)StshPtrs + resIndex))))) {
      sizeLo = *(uint *)(&StshSizes[resIndex]);
      readLo = (uint *)((int)&AgntAnms[0x53].y + 1 + resIndex * 4);
      wantLo = sizeLo - *readLo;
      wantHi =
           (*(int *)((uint8_t *)&StshSizes[resIndex] + 2) -
           *(int *)((int)&AgntAnms[0x53].maxDx + 1 + resIndex * 4)) -
           (uint)(sizeLo < *readLo);
    }
    leftHi = wantHi;
    leftLo = wantLo;
    if (resIndex == 0) {
      if (((*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2)) <= (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2))) &&
         (((*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2)) < (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) || ((uint)StshPtrs[0] < (uint)FMXmsHandle)))) {
        boundHi = ((*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) - (*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2))) -
                (uint)((uint)FMXmsHandle < (uint)StshPtrs[0]);
        if ((boundHi < wantHi) ||
           ((boundHi <= wantHi &&
            ((uint)FMXmsHandle - (uint)StshPtrs[0] <= wantLo)))) {
          chunkLo = (uint)FMXmsHandle - (uint)StshPtrs[0];
          boundHi2 = ((*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) - (*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2))) -
                  (uint)((uint)FMXmsHandle < (uint)StshPtrs[0]);
          chunkHi = boundHi2;
        }
        else {
          chunkHi = wantHi;
          chunkLo = wantLo;
          lenLo = wantLo;
        }
        stshOfs = (uint)StshPtrs[0];
        srcHi = (*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2));
        countLo = chunkLo;
        chunkHiArg = chunkHi;
        mkpRes = ovr_mkp(dstHi,(uint16_t)dstLo,(uint)StshPtrs[0]);
        xms_copyFromBlock((int)mkpRes,lenLo,stshOfs,srcHi,countLo,chunkHiArg);
        carry = CARRY2((uint)StshPtrs[0],chunkLo);
        (*(uint16_t *)((uint8_t *)&(StshPtrs[0]))) = (uint)StshPtrs[0] + chunkLo;
        (*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2)) = (*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2)) + chunkHi + (uint)carry;
        leftLo = wantLo - chunkLo;
        leftHi = (wantHi - chunkHi) - (uint)(wantLo < chunkLo);
        mkpRes = LXURSH_at_(dstSeg,srcPtr,shiftCount);
        dstLo = (uint32_t *)((int)mkpRes + (int)dstLo);
        dstHi = (uint32_t *)((int)dstHi + (chunkLo & 0xf));
      }
      if (leftLo != 0 || leftHi != 0) {
        usedHi = (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) + (*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)) +
                (uint)CARRY2((uint)FMXmsHandle,(uint)FMEmsHandle);
        if (((*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2)) <= usedHi) &&
           (((*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2)) < usedHi ||
            ((uint)StshPtrs[0] < (uint)FMXmsHandle + (uint)FMEmsHandle)))) {
          usedHi2 = (((*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) + (*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)) +
                   (uint)CARRY2((uint)FMXmsHandle,(uint)FMEmsHandle)) - (*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2))) -
                  (uint)((uint)FMXmsHandle + (uint)FMEmsHandle < (uint)StshPtrs[0]);
          if ((usedHi2 < leftHi) ||
             ((usedHi2 <= leftHi &&
              (((uint)FMXmsHandle + (uint)FMEmsHandle) - (uint)StshPtrs[0] <= leftLo)))) {
            chunkLo = ((uint)FMXmsHandle + (uint)FMEmsHandle) - (uint)StshPtrs[0];
            chunkHi = (((*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) + (*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)) +
                        (uint)CARRY2((uint)FMXmsHandle,(uint)FMEmsHandle)) - (*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2))) -
                       (uint)((uint)FMXmsHandle + (uint)FMEmsHandle < (uint)StshPtrs[0]);
          }
          else {
            chunkHi = leftHi;
            chunkLo = leftLo;
          }
          seg = (uint)StshPtrs[0] - (uint)FMXmsHandle;
          srcEmsOfsHi = ((*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2)) - (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2))) -
                        (uint)((uint)StshPtrs[0] < (uint)FMXmsHandle);
          segArg = seg;
          chunkLo1 = chunkLo;
          lenHi = chunkHi;
          mkpRes = ovr_mkp(dstHi,(uint16_t)dstLo,seg);
          ems_memmove1((uint16_t)mkpRes,seg,segArg,srcEmsOfsHi,chunkLo1,lenHi);
          carry = CARRY2((uint)StshPtrs[0],chunkLo);
          (*(uint16_t *)((uint8_t *)&(StshPtrs[0]))) = (uint)StshPtrs[0] + chunkLo;
          (*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2)) = (*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2)) + chunkHi + (uint)carry;
          carry = leftLo < chunkLo;
          leftLo = leftLo - chunkLo;
          leftHi = (leftHi - chunkHi) - (uint)carry;
          mkpRes = LXURSH_at_(dstSeg,srcPtr,shiftCount);
          dstLo = (uint32_t *)((int)mkpRes + (int)dstLo);
          dstHi = (uint32_t *)((int)dstHi + (chunkLo & 0xf));
        }
      }
      usedHi3 = (*(uint16_t *)((uint8_t *)&(FMXmsHandle) + 2)) + (*(uint16_t *)((uint8_t *)&(FMEmsHandle) + 2)) +
              (uint)CARRY2((uint)FMXmsHandle,(uint)FMEmsHandle);
      if ((usedHi3 <= (*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2))) &&
         ((usedHi3 != (*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2)) ||
          ((uint)FMXmsHandle + (uint)FMEmsHandle <= (uint)StshPtrs[0])))) {
        lseek(StshHandles[0],(ulong)(*(uint16_t *)((uint8_t *)&(StshPtrs[0]) + 2)),(int)dstSeg);
      }
      if (leftLo == 0 && leftHi == 0) {
        return wantTotal - wantLo;
      }
    }
    fd = *(int *)((char *)0x2420 + resIndex * 2);
    dstOfs = (uint16_t)dstHi;
    while( true ) {
      if ((leftHi == 0) && (leftLo == 0)) goto next_iteration;
      if ((leftHi != 0) || (rdsz = leftLo, 0xc000 < leftLo)) {
        rdsz = 0xc000;
      }
      readed = read(fd,(uint32_t *)CONCAT22(rdsz,dstLo),(uint)dstSeg);
      if (readed != rdsz) break;
      carry = leftLo < readed;
      leftLo = leftLo - readed;
      leftHi = leftHi - carry;
      dstOfs = (uint16_t)
             ovr_mkp((uint32_t *)(dstOfs + readed),(uint16_t)dstLo,(uint16_t)dstSeg);
      readLo = (uint *)((int)&AgntAnms[0x53].y + 1 + resIndex * 4);
      oldReadLo = *readLo;
      *readLo = *readLo + readed;
      readHi = (int *)((int)&AgntAnms[0x53].maxDx + 1 + resIndex * 4);
      *readHi = *readHi + (uint)CARRY2(oldReadLo,readed);
      dstLo = dstHi;
    }
    printf((char *)((long)&BldInstances[0x49].seg + 1));
    ovr_biosReadKey();
next_iteration:
    wantLo = wantTotal - wantLo;
  }
  return wantLo;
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
  *(uint *)((int)&AgntAnms[0x53].maxDx + 1 + fid * 4) = (*(uint16_t *)((uint8_t *)&(ofs) + 2));
  *(uint16_t *)((int)&AgntAnms[0x53].y + 1 + fid * 4) = (uint16_t)ofs;
  return;
}



/* 474a:06fe */

uint32_t * __cdecl16far stshTell(uint32_t *retStorage,uint16_t file_id)

{
  return (uint32_t *)*(uint16_t *)((int)&AgntAnms[0x53].y + 1 + (int)retStorage * 4);
}



/* 474a:0718 */

void __cdecl16far stshFree(far_t handle)

{
  if ((handle.seg != StshBuf.seg) || (handle.ofs != StshBuf.ofs)) {
    if (HeapReady == '\0') {
      farfree(handle.ofs,handle.seg);
    }
    else {
      ovr_heapFree(handle);
    }
  }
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
    (*(uint16_t *)((uint8_t *)&(r))) =(uint16_t) (far_t far *)StshBuf.ofs;
    if (StshBuf.ofs == 0 && StshBuf.seg == 0) {
      /* farmalloc returns a far pointer in DX:AX; the recovered form kept only its low word for
         `r` and then read the high word from `r`, which was never written - so StshBuf became
         <garbage>:0000 (measured 2D27:0000, i.e. inside the load image) and every write to the
         64 KB stash buffer landed on the running program.  Both halves are captured here. */
      far_t *blk;
      blk = farmalloc((far_t *)0xfa0f,(ulong)ofs << 0x10);
      r = (uint32_t)blk;
      StshBuf.ofs = (*(uint16_t *)((uint8_t *)&(r)));
      StshBuf.seg = (*(uint16_t *)((uint8_t *)&(r) + 2));
    }
  }
  else {
    ovr_fmFreeAudio(0);
    if (nbytes == 0) {
                    /* WARNING: Subroutine does not return */
      ovr_stExit(0x1c);
    }
    do {
      if (HeapReady == '\0') {
        ofs = (uint16_t)farmalloc((far_t *)nbytes,CONCAT22(ofs,(*(uint16_t *)((uint8_t *)&(nbytes) + 2))));
        ofs_00 = (*(uint16_t *)((uint8_t *)&(r) + 2));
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
    (*(uint16_t *)((uint8_t *)&(r))) =(uint16_t) (far_t far *)ovr_mkp((uint32_t *)ofs,ofs_00,ofs);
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
  far_t *pfVar1;
  uint recovered;
  int dxVal;              /* the value the image carries in DX */
  int allocSeg;             /* the segment left in DX after each alloc attempt */
  ulong argPack;            /* the caller's packed argument */
  ulong allocPack;         /* the packed value the retry loop carries */
  uint16_t mallocSeg;
  
  allocPack = argPack & 0xffff0000;
  ovr_fmFreeAudio(0);
  if (retStorage == (far_t *)0x0 && (int)nbytes == 0) {
                    /* WARNING: Subroutine does not return */
    ovr_stExit(0x1c);
  }
  do {
    mallocSeg = (uint16_t)(allocPack >> 0x10);
    if (HeapReady == '\0') {
      pfVar1 = farmalloc(retStorage,CONCAT22(mallocSeg,(int)nbytes));
      allocSeg = dxVal;
    }
    else {
      pfVar1 = ovr_heapMalloc(retStorage,CONCAT22(mallocSeg,(int)nbytes));
      allocSeg = dxVal;
    }
    allocPack = ZEXT24(pfVar1) << 0x10;
    dxVal = allocSeg;
    if (pfVar1 == (far_t *)0x0 && allocSeg == 0) {
      allocPack = ZEXT24(pfVar1) << 0x10;
      recovered = fmMallocRecover();
      if ((recovered & 0xff) == 0) {
        return (far_t *)0x0;
      }
    }
    pfVar1 = (far_t *)(allocPack >> 0x10);
  } while (pfVar1 == (far_t *)0x0 && allocSeg == 0);
  return pfVar1;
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
  allocPtr = stshRealloc(CONCAT22(*(uint16_t *)((int)&FMRingBuf[0].seg + (uint)FMRingIndex * 4),
                                ((far_t *)FMRingBuf + FMRingIndex)->ofs),(long)(vlen + 1));
                    /* Copy sprintfed string to dst */
  copyPtr = strcpy((char *)CONCAT22(lenHi,allocPtr),(char *)src);
  ringIdx = (uint)FMRingIndex;
  *(int *)((int)&FMRingBuf[0].seg + ringIdx * 4) = lenHi;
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
    if (((far_t *)FMRingBuf + i)->ofs != 0 || *(int *)((int)&FMRingBuf[0].seg + (uint)i * 4) != 0) {
      handle.seg = *(uint16_t *)((int)&FMRingBuf[0].seg + (uint)i * 4);
      handle.ofs = ((far_t *)FMRingBuf + i)->ofs;
      stshFree(handle);
    }
    *(uint16_t *)((int)&FMRingBuf[0].seg + (uint)i * 4) = 0;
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
  long *plVar1;
  uint16_t dxSeg;         /* the segment the image holds in DX at entry */
  int diArg;
  
  if ((*(int *)((int)retStorage * 4 + 0xaa2) == 0x7fff) &&
     (*(int *)((int)retStorage * 4 + 0xaa0) == -1)) {
    retStorage2 =
         (long *)open_wait_unlock_and_disk
                           ((char *)*(uint16_t *)((int)retStorage * 4),
                            ((uint16_t *)((int)retStorage * 4))[1]);
    plVar1 = filelength(retStorage2,diArg);
    *(uint16_t *)((int)retStorage * 4 + 0xaa2) = dxSeg;
    *(uint16_t *)((int)retStorage * 4 + 0xaa0) = (uint16_t)plVar1;
    close((int)retStorage2);
  }
  return (uint32_t *)*(uint16_t *)((int)retStorage * 4 + 0xaa0);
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
        plStack_a = (long *)((int)plStack_a - (int)plVar1)) {
      plVar1 = plStack_a;
      if ((-1 < (int)remainHi) && ((0 < (int)remainHi || ((long *)0xc000 < plStack_a)))) {
        plVar1 = (long *)0xc000;
      }
      plVar1 = (long *)read((int)retStorage,(long *)CONCAT22(plVar1,plStack_4),diArg)
      ;
      if ((plVar1 == (long *)0x0) || (plVar1 == (long *)0xffff)) break;
      if (useEms == '\0') {
        xms_copyToBlock(dstOfs,dstSeg,(int)pvStack_6,(uint16_t)plStack_4,(uint)plVar1,0);
      }
      else {
        ems_memmove2(dstOfs,dstSeg,(uint16_t)pvStack_6,(uint16_t)plStack_4,(uint16_t)plVar1,0);
      }
      carry = CARRY2(dstOfs,(uint)plVar1);
      dstOfs = dstOfs + (int)plVar1;
      dstSeg = dstSeg + carry;
      remainHi = remainHi - (plStack_a < plVar1);
    }
    close((int)retStorage);
    handle.seg = (uint16_t)plStack_4;
    handle.ofs = (uint16_t)pvStack_6;
    stshFree(handle);
  }
  return;
}



/* 474a:0cf8 */

stg_tmp_t * __cdecl16far stshLoadGfx(far_t handle)

{
  int nextNext;             /* cmap[+0xf], the next-next block's high word */
  uint16_t prevA;           /* cmap[+9], the previous block's low word */
  uint16_t ctOfs;           /* StshCtPtr2.ofs */
  stg_tmp_t *newHead;       /* ovr_mkp's result for the new head */
  far_t *pfVar4;
  uint16_t dxSeg;           /* the segment the image holds in DX at entry */
  uint16_t hSeg;            /* handle's new segment, from DX */
  uint16_t prevB;           /* cmap[+0xb], the previous block's high word */
  uint16_t headOfs;         /* Stsh_2410_47f6.ofs */
  uint16_t argOfs;          /* the offset ovr_mkp is given */
  uint16_t prevD;           /* cmap[+0xd], the previous block's link word */
  
  handle.ofs = (uint16_t)ovr_mkp((uint32_t *)handle.ofs,handle.seg,argOfs);
  handle.seg = dxSeg;
  if (*(char *)MK_FP(handle.seg, handle.ofs) == '\0') {
    hSeg = dxSeg;
    newHead = (stg_tmp_t *)
             ovr_mkp((uint32_t *)Stsh_2410_47f6.ofs,Stsh_2410_47f6.seg,argOfs);
    if ((hSeg != dxSeg) || (newHead != (stg_tmp_t *)handle.ofs)) {
      nextNext = *(int *)(((stg_tmp_t *)handle.ofs)->cmap + 0xf);
      prevD = *(uint16_t *)(((stg_tmp_t *)handle.ofs)->cmap + 0xd);
      prevB = *(uint16_t *)(((stg_tmp_t *)handle.ofs)->cmap + 0xb);
      prevA = *(uint16_t *)(((stg_tmp_t *)handle.ofs)->cmap + 9);
      if (prevA != 0 || nextNext != 0) {
        *(int *)(prevA + 0xf) = nextNext;
        *(uint16_t *)(prevA + 0xd) = prevD;
      }
      if (prevD != 0 || nextNext != 0) {
        *(uint16_t *)(prevD + 0xb) = prevB;
        *(uint16_t *)(prevD + 9) = prevA;
        ctOfs = StshCtPtr2.ofs;
        prevB = StshCtPtr2.seg;
      }
      StshCtPtr2.seg = prevB;
      StshCtPtr2.ofs = ctOfs;
      headOfs = Stsh_2410_47f6.ofs;
      *(uint16_t *)(((stg_tmp_t *)handle.ofs)->cmap + 0xf) = Stsh_2410_47f6.seg;
      *(uint16_t *)(((stg_tmp_t *)handle.ofs)->cmap + 0xd) = headOfs;
      (((stg_tmp_t *)handle.ofs)->cmap + 0xb)[0] = 0x0;
      (((stg_tmp_t *)handle.ofs)->cmap + 0xb)[1] = 0x0;
      (((stg_tmp_t *)handle.ofs)->cmap + 9)[0] = 0x0;
      (((stg_tmp_t *)handle.ofs)->cmap + 9)[1] = 0x0;
      *(uint16_t far *)((uint8_t far *)MK_FP(Stsh_2410_47f6.seg, Stsh_2410_47f6.ofs) +  0xb) = dxSeg;
      *(uint16_t far *)((uint8_t far *)MK_FP(Stsh_2410_47f6.seg, Stsh_2410_47f6.ofs) +  9) = handle.ofs;
      Stsh_2410_47f6.seg = dxSeg;
      Stsh_2410_47f6.ofs = handle.ofs;
      hSeg = dxSeg;
    }
    if (*(int *)(((stg_tmp_t *)handle.ofs)->cmap + 0x11) == 0 &&
        *(int *)(((stg_tmp_t *)handle.ofs)->cmap + 0x13) == 0) {
      pfVar4 = fmMalloc(*(far_t **)(((stg_tmp_t *)handle.ofs)->cmap + 5),
                        CONCAT22(prevD,
                                 *(uint16_t *)(((stg_tmp_t *)handle.ofs)->cmap + 7)));
      *(uint16_t *)(((stg_tmp_t *)handle.ofs)->cmap + 0x13) = hSeg;
      *(far_t **)(((stg_tmp_t *)handle.ofs)->cmap + 0x11) = pfVar4;
      if (*(int *)(((stg_tmp_t *)handle.ofs)->cmap + 0x11) == 0 &&
          *(int *)(((stg_tmp_t *)handle.ofs)->cmap + 0x13) == 0) {
                    /* WARNING: Subroutine does not return */
        ovr_stExit(0x47);
      }
      stshSeek(StshStrongDatHnd,
               CONCAT22(*(uint16_t *)(((stg_tmp_t *)handle.ofs)->cmap + 3),
                        *(uint16_t *)(((stg_tmp_t *)handle.ofs)->cmap + 1)));
      stshRead();
    }
    handle.ofs = *(uint16_t *)(((stg_tmp_t *)handle.ofs)->cmap + 0x11);
  }
  return (stg_tmp_t *)handle.ofs;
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
        stshRead();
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
  uint16_t *nextSegPtr;
  bool freed;
  undefined1 extraout_AH;
  long *plVar3;
  uint wantOfs;             /* the requested offset: plVar3 + HeapPtr */
  uint bestVal;             /* the best node size seen, or 0xffff */
  undefined1 axHiDead;      /* the AH byte, stored and never read */
  undefined1 retHi;         /* the high byte of the packed return */
  byte extraout_AH_00;
  int wantSeg;              /* the requested offset's high word */
  uint16_t siArg;           /* the value the image leaves in SI */
  uint candSize;            /* the candidate node's size */
  long *diArg;              /* the left operand the image leaves in DI */
  uint bestSize2;           /* the running best size for the second probe */
  uint16_t retOfs;          /* the offset half of the packed return */
  far_t block;
  far_t bestBlock;
  uint16_t bestOfs;
  uint8_t bestSegLo;
  undefined1 bestSegHi;
  uint bestSize;
  uint16_t nodeOfs;
  uint16_t nodeSeg;
  
  freed = ovr_fmFreeAudio(0);
  axHiDead = extraout_AH;
  if (!freed) {
    wantSeg = (*(uint16_t *)((uint8_t *)&(nbytes) + 2)) + (uint)(0xffec < (uint)nbytes);
    plVar3 = LXRSH_at_(diArg,CONCAT22(bestOfs,siArg),bestSegLo);
    wantOfs = (int)plVar3 + HeapPtr;
    wantSeg = wantSeg + (uint)CARRY2((uint)plVar3,HeapPtr);
    bestSize2 = wantOfs;
    if (wantSeg != 0) {
      bestSize2 = 0xffff;
    }
    if (((MUSHandle.ofs != 0 || MUSHandle.seg != 0) && ((wantSeg != 0 || (MUSHandle.seg < wantOfs)))) ||
       ((DIGHandle.ofs != 0 || DIGHandle.seg != 0 && ((wantSeg != 0 || (MUSHandle.seg < wantOfs)))))) {
      ovr_fmFreeAudio(1);
    }
    bestSize = 0xffff;
    HeapPtr = 0xffff;
    freed = false;
    nodeSeg = StshCtPtr2.seg;
    nodeOfs = StshCtPtr2.ofs;
    bestVal = 0xffff;
    while (nodeOfs != 0 || nodeSeg != 0) {
      candSize = bestVal;
      if (*(int *)(nodeOfs + 0x11) != 0 || *(int *)(nodeOfs + 0x13) != 0) {
        if (*(uint *)(nodeOfs + 0x13) < bestSize2) {
          block.seg = *(uint16_t *)(nodeOfs + 0x13);
          block.ofs = *(uint16_t *)(nodeOfs + 0x11);
          stshFree(block);
          *(uint16_t *)(nodeOfs + 0x13) = 0;
          *(uint16_t *)(nodeOfs + 0x11) = 0;
          freed = true;
        }
        else {
          if (*(uint *)(nodeOfs + 0x13) < bestVal) {
            candSize = *(uint *)(nodeOfs + 0x13);
            bestSegLo = (uint8_t)nodeSeg;
            bestSegHi = (undefined1)(nodeSeg >> 8);
            bestOfs = nodeOfs;
            bestSize = bestVal;
          }
          if (*(uint *)(nodeOfs + 0x13) < HeapPtr) {
            HeapPtr = *(uint *)(nodeOfs + 0x13);
          }
        }
      }
      nextSegPtr = (uint16_t *)(nodeOfs + 0xb);
      nodeOfs = *(uint16_t *)(nodeOfs + 9);
      bestVal = candSize;
      nodeSeg = *nextSegPtr;
    }
    retHi = 0;
    if (!freed) {
      if (bestVal == 0xffff) {
        freed = ovr_fmFreeAudio(1);
        if (freed) {
          return CONCAT11(extraout_AH_00,1);
        }
        if (audioBusy == '\0') {
                    /* WARNING: Subroutine does not return */
          ovr_stExit(0x14);
        }
        return (uint)extraout_AH_00 << 8;
      }
      retOfs = (uint16_t)(CONCAT13(bestSegHi,CONCAT12(bestSegLo,bestOfs)) >> 0x10)
      ;
      bestBlock.seg = *(uint16_t *)(bestOfs + 0x13);
      bestBlock.ofs = *(uint16_t *)(bestOfs + 0x11);
      stshFree(bestBlock);
      retOfs = (uint16_t)(CONCAT13(bestSegHi,CONCAT12(bestSegLo,bestOfs)) >> 0x10)
      ;
      *(uint16_t *)(bestOfs + 0x13) = 0;
      *(uint16_t *)(bestOfs + 0x11) = 0;
      retHi = 0x24;
      HeapPtr = bestSize;
    }
  }
  return CONCAT11(retHi,1);
}


