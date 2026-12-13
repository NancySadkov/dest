/*
 * ovc20_stash.c - recovered from STRONG.EXE
 * memory block: OVC20_stash.c
 * range: 4b0a:0000 - 4b0a:1faf
 * functions: 23
 */
#include "recovered.h"


/* 4b0a:0000 */

/* Remaps unique colors, such as the those in portraits and biome skylines */

void __cdecl16far stshUniqueColorsRemap(stg_tmp_t *gfx,uint16_t arg2)

{
  uint16_t si;
  uint16_t i;
  uint colorIdx;            /* 0 .. 0x100: the palette entry being remapped */
  uint16_t gfxSegArg;       /* the segment of the graphic the palette is read from */
  uint8_t cmap [769];
  uint8_t c;
  
  for (i = 0; i < 64000; i = i + 1) {
    c = *(byte *)((gfx->aptr).ofs + i);
    if ((c < 0x50) || (0x7f < c)) {
      if ((0x7f < c) && (c < 0xd0)) {
        c = c - 0x30;
      }
    }
    else {
      c = c + 0x50;
    }
    *(uint8_t *)((gfx->aptr).ofs + i) = c;
  }
  _fmemmove((char far *)MK_FP(_SS,cmap),(char far *)MK_FP(gfxSegArg,gfx),0x300);
  for (colorIdx = 0; colorIdx < 0x100; colorIdx = colorIdx + 1) {
    if ((colorIdx < 0x50) || (0x9f < colorIdx)) {
      si = colorIdx;
      if ((0x9f < colorIdx) && (colorIdx < 0xd0)) {
        si = colorIdx - 0x50;
      }
    }
    else {
      si = colorIdx + 0x30;
    }
    gfx->cmap[colorIdx * 3] = cmap[si * 3];
    gfx->cmap[colorIdx * 3 + 1] = cmap[si * 3 + 1];
    gfx->cmap[colorIdx * 3 + 2] = cmap[si * 3 + 2];
  }
  return;
}



/* 4b0a:010c */

/* Walk both stash chains and print each node.  Re-derived from the image: the head of the first
   chain is StshCacheTail (47fa/47fc) and its link is at +9/+0xb; the second chain starts at
   StshCacheHead (47f6/47f8) and links through +0xd/+0xf.  Each node is a cte_t: `ofs` at +1,
   `sz` at +5, `info[12]` at +9 (the long at +0x11 is printed as "@%lx").  The count of nodes is
   printed after each pass and the key wait comes from the overlay manager. */
void __cdecl16far ovc20_textLenLoc(void)

{
  cte_t far *node;
  uint16_t count;

  count = 0;
  node = (cte_t far *)MK_FP(StshCacheTail.seg,StshCacheTail.ofs);
  while (node != (cte_t far *)0) {
    printf("uc%lx %d len %ld loc %ld \r",(uint32_t)node,count,node->sz,node->ofs,
           *(uint32_t far *)(node->info + 8));
    count++;
    node = (cte_t far *)MK_FP(*(uint16_t far *)(node->info + 2),
                              *(uint16_t far *)(node->info + 0));
  }
  printf("N UP = %d \r",count);
  gameProcessKey();
  count = 0;
  node = (cte_t far *)MK_FP(StshCacheHead.seg,StshCacheHead.ofs);
  while (node != (cte_t far *)0) {
    printf("dc%lx %d ln %ld lc %ld @%lx \r",(uint32_t)node,count,node->sz,node->ofs,
           *(uint32_t far *)(node->info + 8));
    count++;
    node = (cte_t far *)MK_FP(*(uint16_t far *)(node->info + 6),
                              *(uint16_t far *)(node->info + 4));
  }
  printf("N DOWN = %d \r",count);
  gameProcessKey();
  return;
}



/* 4b0a:01f8 */

/* Grabs LBM with transparency remap */

stg_tmp_t * __cdecl16far grabLbmTR(int16_t file_id)

{
  uint32_t r;
  far_t pixels;
  far_t pixels_00;
  
  (*(uint16_t *)((uint8_t *)&(r))) = grabLbm(file_id,0,0);
  pixels.seg = (((stg_tmp_t *)r)->aptr).seg;
  pixels.ofs = (&((stg_tmp_t *)r)->aptr)->ofs;
  grabRemap(pixels,0x14,0x0);
  pixels_00.seg = (((stg_tmp_t *)r)->aptr).seg;
  pixels_00.ofs = (&((stg_tmp_t *)r)->aptr)->ofs;
  grabRemap(pixels_00,0xff,0x0);
  return (stg_tmp_t *)r;
}



/* 4b0a:024e */

void __cdecl16far stgFreeTmp(stg_tmp_t *tg,uint16_t arg2)

{
  uint16_t arg06;
  far_t handle;
  far_t handle_00;
  
  handle.seg = (tg->bptr).seg;
  handle.ofs = (&tg->bptr)->ofs;
  stshFree(handle);
  handle_00.seg = arg06;
  handle_00.ofs = (uint16_t)tg;
  stshFree(handle_00);
  return;
}



/* 4b0a:0276 */

void __cdecl16far stubyBufSrcToDst(int src,int dst,uint16_t arg3)

{
  uint16_t gfxOfs;          /* the source entry's offset, copied across */
  uint16_t j;
  uint16_t i;
  
  for (i = 0; (int)i < 3; i = i + 1) {
    for (j = 0; (int)j < 3; j = j + 1) {
      gfxOfs = ((far_t far *)BldGfxNormal + j + (src + i) * 3)->ofs;
      *(uint16_t *)((int)&BldGfxNormal[0].seg + (dst + i) * 0xc + j * 4) =
           *(uint16_t *)((int)&BldGfxNormal[0].seg + (src + i) * 0xc + j * 4);
      ((far_t far *)BldGfxNormal + j + (dst + i) * 3)->ofs = gfxOfs;
      gfxOfs = ((far_t far *)BldGfxRuin + j + (src + i) * 3)->ofs;
      *(uint16_t *)((int)&BldGfxRuin[0].seg + (dst + i) * 0xc + j * 4) =
           *(uint16_t *)((int)&BldGfxRuin[0].seg + (src + i) * 0xc + j * 4);
      ((far_t far *)BldGfxRuin + j + (dst + i) * 3)->ofs = gfxOfs;
    }
  }
  return;
}



/* 4b0a:032c */

void __cdecl16far stshStubifyFromSrc(int src,int dst,uint16_t arg3)

{
  uint16_t gfxOfs;          /* the source entry's offset, copied across */
  uint16_t i;
  
  for (i = 0; (int)i < 3; i = i + 1) {
    gfxOfs = ((far_t far *)BldGfxNormal + i + src * 3)->ofs;
    BldGfxNormal[dst * 3 + i].seg =
         BldGfxNormal[src * 3 + i].seg;
    ((far_t far *)BldGfxNormal + i + dst * 3)->ofs = gfxOfs;
    gfxOfs = ((far_t far *)BldGfxRuin + i + src * 3)->ofs;
    BldGfxRuin[dst * 3 + i].seg =
         BldGfxRuin[src * 3 + i].seg;
    ((far_t far *)BldGfxRuin + i + dst * 3)->ofs = gfxOfs;
  }
  return;
}



/* 4b0a:03cd */

void __cdecl16far StubifyCopy1to0_alt(int index)

{
  uint16_t gfxOfs;          /* the source entry's offset, copied across */
  
  gfxOfs = ((far_t *)(BldGfxNormal + 1) + index * 3)->ofs;
  BldGfxNormal[index * 3].seg =
       BldGfxNormal[1 + index * 3].seg;
  ((far_t far *)BldGfxNormal + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxNormal + 1) + index * 3)->ofs;
  BldGfxNormal[2 + index * 3].seg =
       BldGfxNormal[1 + index * 3].seg;
  ((far_t *)(BldGfxNormal + 2) + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxRuin + 1) + index * 3)->ofs;
  BldGfxRuin[index * 3].seg =
       BldGfxRuin[1 + index * 3].seg;
  ((far_t far *)BldGfxRuin + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxRuin + 1) + index * 3)->ofs;
  BldGfxRuin[2 + index * 3].seg =
       BldGfxRuin[1 + index * 3].seg;
  ((far_t *)(BldGfxRuin + 2) + index * 3)->ofs = gfxOfs;
  return;
}



/* 4b0a:04a7 */

void __cdecl16far stshStubifyCopy1to0(int index)

{
  uint16_t gfxOfs;
  
  gfxOfs = ((far_t *)(BldGfxNormal + 1) + index * 3)->ofs;
  BldGfxNormal[index * 3].seg =
       BldGfxNormal[1 + index * 3].seg;
  ((far_t far *)BldGfxNormal + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxNormal + 1) + index * 3)->ofs;
  BldGfxNormal[2 + index * 3].seg =
       BldGfxNormal[1 + index * 3].seg;
  ((far_t *)(BldGfxNormal + 2) + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxNormal + 4) + index * 3)->ofs;
  BldGfxNormal[3 + index * 3].seg =
       BldGfxNormal[4 + index * 3].seg;
  ((far_t *)(BldGfxNormal + 3) + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxNormal + 4) + index * 3)->ofs;
  BldGfxNormal[5 + index * 3].seg =
       BldGfxNormal[4 + index * 3].seg;
  ((far_t *)(BldGfxNormal + 5) + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxNormal + 7) + index * 3)->ofs;
  BldGfxNormal[6 + index * 3].seg =
       BldGfxNormal[7 + index * 3].seg;
  ((far_t *)(BldGfxNormal + 6) + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxNormal + 7) + index * 3)->ofs;
  BldGfxNormal[8 + index * 3].seg =
       BldGfxNormal[7 + index * 3].seg;
  ((far_t *)(BldGfxNormal + 8) + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxRuin + 1) + index * 3)->ofs;
  BldGfxRuin[index * 3].seg =
       BldGfxRuin[1 + index * 3].seg;
  ((far_t far *)BldGfxRuin + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxRuin + 1) + index * 3)->ofs;
  BldGfxRuin[2 + index * 3].seg =
       BldGfxRuin[1 + index * 3].seg;
  ((far_t *)(BldGfxRuin + 2) + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxRuin + 4) + index * 3)->ofs;
  BldGfxRuin[3 + index * 3].seg =
       BldGfxRuin[4 + index * 3].seg;
  ((far_t *)(BldGfxRuin + 3) + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxRuin + 4) + index * 3)->ofs;
  BldGfxRuin[5 + index * 3].seg =
       BldGfxRuin[4 + index * 3].seg;
  ((far_t *)(BldGfxRuin + 5) + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxRuin + 7) + index * 3)->ofs;
  BldGfxRuin[6 + index * 3].seg =
       BldGfxRuin[7 + index * 3].seg;
  ((far_t *)(BldGfxRuin + 6) + index * 3)->ofs = gfxOfs;
  gfxOfs = ((far_t *)(BldGfxRuin + 7) + index * 3)->ofs;
  BldGfxRuin[8 + index * 3].seg =
       BldGfxRuin[7 + index * 3].seg;
  ((far_t *)(BldGfxRuin + 8) + index * 3)->ofs = gfxOfs;
  return;
}



/* 4b0a:0721 */
void __cdecl16far stshWriteFile(int fhandle,far_t buf,DW sz,uint16_t arg4,uint16_t arg5)

{
  uint16_t remaining;
  uint16_t wrsz;
  uint32_t lin;             /* buf.seg:buf.ofs as a linear address, for the normalisation */

  do {
    if ((0 < (int)sz.hi) || ((wrsz = sz.lo, -1 < (long)CONCAT22(sz.hi, sz.lo) && (0xbfff < sz.lo)))) {
      wrsz = 0xc000;
    }
    /* 4b0a:0740..0751: the original normalises the source far pointer with mkp(seg,ofs) before
       every write and stores BOTH halves back.  The recovered form called the unprototyped
       `ovr_mkp`, kept only its AX and read the segment half from an uninitialised `pbuf`, so the
       second chunk of any multi-chunk write went to a garbage segment - the loop this run gets
       stuck in (cslog: stshWriteFile at 22b5:0908 cycling, then a transfer to CS 0000). */
    lin = ((uint32_t)buf.seg << 4) + buf.ofs;
    buf.seg = (uint16_t)(lin >> 4);
    buf.ofs = (uint16_t)(lin & 0xf);
    write(fhandle,MK_FP(buf.seg,buf.ofs),wrsz);
    buf.ofs = buf.ofs + wrsz;
    remaining = sz.lo - wrsz;
    sz.hi = sz.hi - (sz.lo < wrsz);
    sz.lo = remaining;
  } while (remaining != 0 || sz.hi != 0);
  return;
}


/* 4b0a:077a */
void __cdecl16far stshReadFile(int handle,far_t dst,DW nbytes,uint16_t arg4)

{
  uint16_t remaining;
  uint16_t dstSeg;
  uint chunkLen;            /* bytes handled in this pass, at most 0xc000 */
  uint16_t diArg;           /* the value the image leaves in DI */
  far_t pdst;
  uint32_t lin;             /* dst.seg:dst.ofs as a linear address, for the normalisation */
  
  do {
    if ((0 < (int)nbytes.hi) || ((chunkLen = nbytes.lo, -1 < (long)CONCAT22(nbytes.hi, nbytes.lo) && (0xbfff < nbytes.lo)))) {
      chunkLen = 0xc000;
    }
    else {
      chunkLen = nbytes.lo;
    }
    /* 4b0a:0799..07a7: before every read the original normalises the destination far pointer with
       mkp(seg,ofs) and stores BOTH halves back, then does `add [bp+8],si` (offset += chunk) with no
       carry.  The recovered form skipped the normalisation, so once `dst.ofs` passed 0xffff the
       pointer wrapped inside the same segment: the second chunk of the 0x11d0f-byte stash index
       (0xc000 then 0x5d0f) was read onto the running program instead of the buffer. */
    lin = ((uint32_t)dst.seg << 4) + dst.ofs;
    dst.seg = (uint16_t)(lin >> 4);
    dst.ofs = (uint16_t)(lin & 0xf);
    read(handle,(void far *)MK_FP(dst.seg,dst.ofs),chunkLen);
    dst.ofs = dst.ofs + chunkLen;
    remaining = nbytes.lo - chunkLen;
    nbytes.hi = nbytes.hi - (nbytes.lo < chunkLen);
    nbytes.lo = remaining;
  } while (remaining != 0 || nbytes.hi != 0);
  return;
}


/* 4b0a:07d3 */

/* anms points to the array 0x1e sized anim_t entries,
   the last entry has nframes == 0
   the seq can have upto nanims total
   the function returns array of anim file stubs */

spr_t * __cdecl16far stshSpriteStub(anm_t *anms,uint16_t nanims)

{
  uint16_t k;
  uint16_t pd;
  int retVal;               /* the value every return path produces */
  uint16_t j;
  far_t *diArg;             /* the value the image leaves in DI */
  uint16_t i;
  far_t dst;
  far_t pstub;
  
  if (StshSprIndex < 0x4f) {
    /* 4b0a:07ed..0827: the record to clear is StshSprites + StshSprIndex*0xb0, and its segment
       is StshSprites' HIGH word:

           07ED mov ax,word ptr es:[0x9088]   ; the old StshSprIndex
           07F1 inc word ptr es:[0x9088]
           07F6 mov dx,0xb0 / imul dx         ; ax = index * 0xb0
           0800 mov dx,word ptr es:[0x908a]   ; StshSprites.ofs + ...
           0805 add dx,ax
           0807 push word ptr es:[0x908c]     ; StshSprites.seg
           080C push dx                       ; ...and the summed offset
           080D lcall mkp                     ; normalise to DX:AX
           0827 push 0 / push 0xb0 / push dst / lcall _fsetmem

       The recovered form cast the pointer itself to uint16_t and stored that in dst.SEG, so the
       fill's segment became the pointer's offset (measured 0x0009) and _fsetmem zeroed 0xb0
       bytes at 0009:004c - inside the interrupt vector table.  That wiped int 21h / 24h / 1ah,
       after which ioErrorHndlrInstall's `int 21h` took an all-zero vector and jumped to
       0000:0000, where the CPU executed the table bytes and ran off into segment 0. */
    {
      spr_t far *rec;

      /* The record to clear is StshSprites[StshSprIndex]; its segment is the pointer's high
         word and its offset the low one, exactly as 4b0a:0800..080c pushes es:[0x908a] and
         es:[0x908c]. */
      rec = StshSprites + StshSprIndex;
      dst.seg = *(uint16_t *)((uint8_t *)&(rec) + 2);
      dst.ofs = (uint16_t)rec;
      StshSprIndex = StshSprIndex + 1;
    }
    _fsetmem(MK_FP(dst.seg,dst.ofs),0xb0,0);
    /* 4b0a:083f..08c4 keeps ES = dst.seg throughout and addresses each field as
       es:[dst.ofs + frmid*4 + {0/+2 = the anm far pointer, 0x58 = stub ofs, 0x5a = stub seg}].
       The recovered form wrote those fields through NEAR pointers, i.e. into DS at the record's
       stash-segment offset, which lands in the middle of DGROUP. */
    i = 0;
    while ((i < nanims && (anms[i].nframes != 0x0))) {
      k = (uint16_t)(anms + i)->frmid;
      pd = dst.ofs + k * 4;
      *(uint16_t far *)((uint8_t far *)MK_FP(dst.seg,pd) + 2) = nanims;
      *(anm_t * far *)MK_FP(dst.seg,pd) = anms + i;
      for (j = 0; j < (&anms->nframes)[(int)((long)(int)i * 0x1e)]; j = j + 1) {
        if (j == 0) {
          /* 4b0a:089c takes the stub from stshAllocStub as DX:AX and stores AX at +0x58 and DX
             at +0x5a.  The recovered form called the `undefined` ovr_ wrapper - which keeps only
             AX - and filled the segment half from `(i * 0x1e) >> 16`, i.e. always 0. */
          pstub = stshAllocStub();
          retVal = dst.ofs + k * 4;
          *(uint16_t far *)((uint8_t far *)MK_FP(dst.seg,retVal) + 0x5a) = pstub.seg;
          *(uint16_t far *)((uint8_t far *)MK_FP(dst.seg,retVal) + 0x58) = pstub.ofs;
        }
        else {
          stshAllocStub();
        }
      }
      i = i + 1;
    }
    return (spr_t *)dst.ofs;
  }
                    /* WARNING: Subroutine does not return */
  stExit(0x36);
}



/* 4b0a:08ee */

/* Allocates a size-rounded block while the archive allocation counter is below 0xd93. */

undefined1 * __cdecl16far ovc20_allocBlock(far_t buf,DW sz)

{
  far_t padOfs;
  uint32_t *newRec;         /* the record ovr_mkp builds and this returns */
  uint16_t bpArg;
  bool carry;               /* the carry out of StshCtOfs.lo + the size */
  far_t fVar3;
  long mulHi;               /* the multiply's other operand */
  uint16_t const1000;       /* 0x1000, the record's size argument */
  uint16_t ctLo;            /* StshCtOfs.lo, copied into the new record */
  long *mulPtr;             /* LXMUL_at_'s return storage */
  uint16_t mulLo;           /* the multiply's low word */
  
  if (StshCount < 0xd93) {
    StshCount = StshCount + 1;
    LXMUL_at_(mulPtr,CONCAT22(bpArg,mulLo),mulHi);
    const1000 = 0x1000;
    fVar3.seg = (uint16_t)mulPtr;
    fVar3.ofs = 0x1000;
    padOfs.seg = bpArg;
    padOfs.ofs = mulLo;
    fVar3 = PADD_at_(fVar3,padOfs);
    fVar3.seg = fVar3.seg;
    newRec = mkp((uint32_t *)fVar3.ofs,fVar3.seg,const1000);
    *(uint16_t *)((int)newRec + 7) = sz.hi;
    *(uint16_t *)((int)newRec + 5) = sz.lo;
    *(undefined1 *)CONCAT22(fVar3.seg,newRec) = 0;
    ctLo = StshCtOfs.lo;
    *(uint16_t *)((int)newRec + 3) = StshCtOfs.hi;
    *(uint16_t *)((int)newRec + 1) = ctLo;
    *(uint16_t *)((int)newRec + 0x13) = 0;
    *(uint16_t *)((int)newRec + 0x11) = 0;
    carry = CARRY2(StshCtOfs.lo,sz.lo);
    StshCtOfs.lo = StshCtOfs.lo + sz.lo;
    StshCtOfs.hi = StshCtOfs.hi + sz.hi + (uint)carry;
    *(uint16_t *)((int)newRec + 0xb) = 0;
    *(uint16_t *)((int)newRec + 9) = 0;
    *(uint16_t *)((int)newRec + 0xf) = 0;
    *(uint16_t *)((int)newRec + 0xd) = 0;
    stshWriteFile(StshFile,buf,sz,0,0);
    stshFree(buf);
    return (undefined1 *)newRec;
  }
                    /* WARNING: Subroutine does not return */
  stExit(0x24);
}



/* 4b0a:09ce */
cte_t * __cdecl16far stshStoreFile(uint8_t *data,uint16_t arg2)

{
  far_t buf;
  uint16_t ctOfsLo;
  uint16_t sizeLo;
  cte_t *newRec;            /* the record ovr_mkp builds and this returns */
  uint16_t bpArg;
  bool carry;
  far_t fVar4;
  uint16_t recSeg;          /* the new record's segment, from the caller's stack */
  DW sz_00;
  far_t handle;
  DW DStack_c;
  DW sz;
  uint16_t szHi;            /* the size's high word */
  uint16_t mulLo;           /* the low word of the multiply */
  uint16_t ofs;
  
  if (5 < *data) {
                    /* WARNING: Subroutine does not return */
    stExit(0x18);
  }
                    /* WARNING: Switch is manually overridden */
  switch((uint32_t)*(uint16_t *)((uint)*data * 2 + 0xb69)) {
  case 0x4ba94:
    return (cte_t *)data;
  case 0x4ba9d:
    sz.lo = *(uint *)(data + 1) + 9;
    sz.hi = *(int *)(data + 3) + (uint)(0xfff6 < *(uint *)(data + 1));
    break;
  case 0x4bab6:
    sz.lo = *(uint *)(data + 6) + 0xe;
    sz.hi = *(int *)(data + 8) + (uint)(0xfff1 < *(uint *)(data + 6));
    break;
  case 0x4bacf:
    sz.lo = *(int *)(data + 5) + 0xd;
    sz.hi = 0;
    break;
  case 0x4bae3:
    sz.lo = *(uint *)(data + 0xc) + 0x14;
    sz.hi = *(int *)(data + 0xe) + (uint)(0xffeb < *(uint *)(data + 0xc));
  }
  sizeLo = sz.lo;
  if (StshCount < 0xd93) {
    StshCount = StshCount + 1;
    LXMUL_at_((long *)sz.lo,CONCAT22(szHi,sz.hi),CONCAT22(bpArg,mulLo));
    DStack_c.lo = 0x1000;
    fVar4.seg = szHi;
    fVar4.ofs = sz.hi;
    fVar4 = PADD_at_(far_from_u32(CONCAT22(DStack_c.hi, DStack_c.lo)),fVar4);
    ofs = fVar4.seg;
    newRec = (cte_t *)mkp((uint32_t *)fVar4.ofs,ofs,0x1000);
    (newRec->sz).hi = sz.hi;
    (&newRec->sz)->lo = sizeLo;
    ((cte_t *)CONCAT22(ofs,newRec))->state = 0x0;
    ctOfsLo = StshCtOfs.lo;
    (newRec->ofs).hi = StshCtOfs.hi;
    (&newRec->ofs)->lo = ctOfsLo;
    (newRec->info + 10)[0] = 0x0;
    (newRec->info + 10)[1] = 0x0;
    (newRec->info + 8)[0] = 0x0;
    (newRec->info + 8)[1] = 0x0;
    carry = CARRY2(StshCtOfs.lo,sizeLo);
    StshCtOfs.lo = StshCtOfs.lo + sizeLo;
    StshCtOfs.hi = StshCtOfs.hi + sz.hi + (uint)carry;
    (newRec->info + 2)[0] = 0x0;
    (newRec->info + 2)[1] = 0x0;
    newRec->info[0] = 0x0;
    newRec->info[1] = 0x0;
    (newRec->info + 6)[0] = 0x0;
    (newRec->info + 6)[1] = 0x0;
    (newRec->info + 4)[0] = 0x0;
    (newRec->info + 4)[1] = 0x0;
    if (DebugVerbose != false) {
      printf("type %d len %ld \r",*data,sz);
      biosReadKey();
    }
    sz_00.hi = sz.hi;
    sz_00.lo = sizeLo;
    buf.seg = recSeg;
    buf.ofs = (uint16_t)data;
    stshWriteFile(StshFile,buf,sz_00,0,0);
    handle.seg = recSeg;
    handle.ofs = (uint16_t)data;
    stshFree(handle);
    return newRec;
  }
                    /* WARNING: Subroutine does not return */
  stExit(0x24);
}


/* 4b0a:0b75 */

uint16_t __cdecl16far stshDecVocSampleRate(uint8_t encfreq)

{
  long lVar1;
  
  lVar1 = ((long)(1000000) / (long)((long)(int)(0x100 - (uint)encfreq)));
  return (uint16_t)lVar1;
}



/* 4b0a:0b9c */
void __cdecl16far stshInitAudioAssets(char grab)

{
  char *extPos;             /* _fstrstr's ".xmi" result */
  long *plVar2;
  uint16_t freq;
  uint32_t *fileSizePtr;    /* ovr_stshFilesize's result */
  int sizeHighA;            /* DX + (0xfff2 < fileSizePtr) */
  int readA;                /* ovr_stshRead's result */
  int zeroA;                /* the low word initialiser for the .voc size sum */
  int sizeLowB;             /* sumLo + 0xb */
  void *pvVar5;
  uint16_t file_id;
  cte_t *storedPtr;         /* stshStoreFile's result */
  far_t far *pfVar7;
  far_t stub;               /* stshAllocStub's DX:AX as one far pointer */
  uint sumLo;
  uint blkLen;              /* the .voc block length being stored */
  int dxVal;                /* DX at entry: the size's high word, then the handle segment */
  int deadSeg;              /* the DX residue, overwritten before any read */
  int sizeLowA;             /* (int)fileSizePtr + 0xd, the .xmi allocation size */
  int readB;                /* ovr_stshRead's result for the .xmi */
  int zeroB;                /* the high word initialiser for the .voc size sum */
  int sizeHighB;            /* sumHi + (0xfff2 < blkLen) */
  int entryOfs;             /* the new record's offset */
  int readC;                /* ovr_stshRead's result for the .voc */
  int handleSeg;            /* 0x1703, the stored handle's segment */
  uint16_t *namePtr;        /* the name table entry for entry i */
  uint sumHi;
  uint16_t siArg;
  uint16_t i;
  far_t far *diArg;
  uint16_t entrySeg;
  bool carry;
  uint8_t blkSize;
  undefined1 blkSizeHi;
  voc_t voc;
  uint bestLo;              /* the largest block's low word */
  uint bestHi;              /* the largest block's high word */
  
  AudioAssetsReady1 = 1;
  AudioAssetsReady2 = 1;
  bestHi = 0;
  bestLo = 0;
  i = 0;
  do {
                    /* ;0x90 = total .xmi and .voc files */
    if (0x89 < (int)i) {
      return;
    }
    /* idx = AudioFileIds[i]; the name is StshNames[idx] (both far-pointer tables, so the
       original walks them with a 4-byte stride) */
    namePtr = (uint16_t *)((uint8_t far *)StshNames + (uint16_t)AudioFileIds[i] * 4);
    extPos = _fstrstr((char *)CONCAT22(namePtr[1],(char *)*namePtr),".xmi");
    if (extPos == (char *)0x0 && dxVal == 0) {
      *(uint16_t *)(&AudioHandles[i]) = 1;
    }
    else {
      *(uint16_t *)(&AudioHandles[i]) = 0;
    }
    if (grab == '\0') {
      /* The record table is AudioSeg[138], an array of far pointers.  Original 0x0eb8 is
         `mov cx,0x48 / mov es,cx / mov es:[bx+2],dx / mov es:[bx],ax` with bx = i*4.
         The recovered form indexed a pointer with no segment - `(uint16_t *)(i * 4)` - so the
         compiler emitted `xor ax,ax / mov es,ax` and each store landed at 0000:i*4; at i = 0x21
         that is the INT 21h vector, which is what crashed the machine (caught with a write watch
         on linear 00000084). */
      stub = stshAllocStub();
      ((uint16_t far *)AudioSeg)[i * 2 + 1] = stub.seg;
      ((uint16_t far *)AudioSeg)[i * 2] = stub.ofs;
      deadSeg = stub.seg;
    }
    else {
      if (*(int *)(&AudioHandles[i]) == 0) {
        fileSizePtr = stshFilesize((uint32_t *)*(uint16_t near *)(i * 2),(uint16_t)diArg);
        sizeLowA = (int)fileSizePtr + 0xd;
        sizeHighA = ((uint16_t)((uint32_t)fileSizePtr >> 16)) + (uint)((uint32_t *)0xfff2 < fileSizePtr);
        pvVar5 = stshAlloc(CONCAT13((char)((uint)sizeHighA >> 8),CONCAT12((char)sizeHighA,sizeLowA)));
        {
          uint8_t far *handle;
          /* 014B: the table lives in AudioHandles' own segment, not at DS offset i*4. */
          ((uint16_t far *)((uint8_t far *)&AudioHandles[0] + i * 4))[1] = sizeLowA;
          ((uint16_t far *)((uint8_t far *)&AudioHandles[0] + i * 4))[0] = (uint16_t)pvVar5;
          handle = (uint8_t far *)*(uint32_t far *)&AudioHandles[i];
          *handle = 3;
          *(uint16_t far *)(handle + 3) = 0;
          *(uint16_t far *)(handle + 1) = 0;
          *(uint16_t far *)(handle + 5) = (uint16_t)fileSizePtr;
        }
        file_id = stshOpen((uint16_t)AudioFileIds[i]);
        readA = stshRead(file_id,&voc,0x20);
        if (readA != 0 || sizeLowA != 0) {
                    /* WARNING: Subroutine does not return */
          stExit(0x20);
        }
        ((anm_t *)((i << 2)))->x = 0;
      }
      else {
        file_id = stshOpen((uint16_t)AudioFileIds[i]);
        readB = stshRead(file_id,&voc,0x20);
        if (readB != 0 || dxVal != 0) {
                    /* WARNING: Subroutine does not return */
          stExit(0x20);
        }
        blkSizeHi = 0;
        zeroA = 0;
        zeroB = 0;
        blkSize = voc.blksz[0];
        plVar2 = LXLSH_at_((long *)0x0,CONCAT22(diArg,(uint)voc.blksz[0]),(byte)siArg);
        sumLo = CONCAT11(blkSizeHi,blkSize) + (int)plVar2;
        blkLen = sumLo - 2;
        sumHi = (zeroA + zeroB + (uint)CARRY2(CONCAT11(blkSizeHi,blkSize),(uint)plVar2) +
                 (uint)voc.blksz[2]) - (uint)(sumLo < 2);
        sizeLowB = sumLo + 0xb;
        sizeHighB = sumHi + (0xfff2 < blkLen);
        pvVar5 = stshAlloc(CONCAT13((char)((uint)sizeHighB >> 8),CONCAT12((char)sizeHighB,sizeLowB)));
        ((uint16_t *)(i * 4))[1] = sizeLowB;
        *(uint16_t *)(i * 4) =(uint16_t)( pvVar5);
        *(undefined1 *)*(uint32_t *)(i << 2) = 3;
        entrySeg = (uint16_t)((ulong)*(uint32_t *)(i << 2) >> 0x10);
        entryOfs = (int)*(uint32_t *)(i << 2);
        *(uint16_t *)(entryOfs + 3) = 0;
        *(uint16_t *)(entryOfs + 1) = 0;
        *(uint *)((int)*(uint32_t *)(i << 2) + 5) = blkLen;
        if ((bestHi <= sumHi) && ((sumHi != bestHi || (bestLo <= blkLen)))) {
          carry = 0xfff2 < blkLen;
          blkLen = sumLo + 0xb;
          bestHi = sumHi + carry;
          bestLo = blkLen;
        }
        readC = stshRead(file_id,(uint8_t far *)pvVar5 + 0xd,sizeLowB);
        if (readC != 0 || blkLen != 0) {
                    /* WARNING: Subroutine does not return */
          stExit(0x20);
        }
        freq = stshDecVocSampleRate(voc.freq);
        handleSeg = 0x1703;
        ((anm_t *)((i << 2)))->x = freq;
      }
      stshClose(file_id);
      storedPtr = stshStoreFile((uint8_t *)*(uint16_t *)(i * 4),(char)((uint16_t *)(i * 4))[1]);
      ((uint16_t *)(i * 4))[1] = handleSeg;
      *(uint16_t *)(i * 4) =(uint16_t)( storedPtr);
    }
    i = i + 1;
    dxVal = handleSeg;
  } while( true );
}


/* 4b0a:0eda */
long * __cdecl16far stshAlloc_2(long *retStorage,DW sz)

{
  far_t padOfs;
  uint32_t *newRec;         /* the record ovr_mkp builds and this returns */
  uint16_t bpArg;
  bool carry;               /* the carry out of StshCtOfs.lo + the size */
  far_t fVar3;
  long mulHi;               /* the multiply's other operand */
  uint16_t const1000;       /* 0x1000, the record's size argument */
  uint16_t ctLo;            /* StshCtOfs.lo, copied into the new record */
  long *mulPtr;             /* LXMUL_at_'s return storage */
  uint16_t mulLo;           /* the multiply's low word */
  
  if (StshCount < 0xd93) {
    StshCount = StshCount + 1;
    LXMUL_at_(mulPtr,CONCAT22(bpArg,mulLo),mulHi);
    const1000 = 0x1000;
    fVar3.seg = (uint16_t)mulPtr;
    fVar3.ofs = 0x1000;
    padOfs.seg = bpArg;
    padOfs.ofs = mulLo;
    fVar3 = PADD_at_(fVar3,padOfs);
    fVar3.seg = fVar3.seg;
    newRec = mkp((uint32_t *)fVar3.ofs,fVar3.seg,const1000);
    *(uint16_t *)((int)newRec + 7) = sz.lo;
    *(uint16_t *)((int)newRec + 5) =(uint16_t)( retStorage);
    *(undefined1 *)CONCAT22(fVar3.seg,newRec) = 0;
    ctLo = StshCtOfs.lo;
    *(uint16_t *)((int)newRec + 3) = StshCtOfs.hi;
    *(uint16_t *)((int)newRec + 1) = ctLo;
    *(uint16_t *)((int)newRec + 0x13) = 0;
    *(uint16_t *)((int)newRec + 0x11) = 0;
    carry = CARRY2(StshCtOfs.lo,(uint)retStorage);
    StshCtOfs.lo = StshCtOfs.lo + (int)retStorage;
    StshCtOfs.hi = StshCtOfs.hi + sz.lo + (uint)carry;
    *(uint16_t *)((int)newRec + 0xb) = 0;
    *(uint16_t *)((int)newRec + 9) = 0;
    *(uint16_t *)((int)newRec + 0xf) = 0;
    *(uint16_t *)((int)newRec + 0xd) = 0;
    return (long *)newRec;
  }
                    /* WARNING: Subroutine does not return */
  stExit(0x24);
}


/* 4b0a:0f95 */
uint32_t * __cdecl16far stshWrite(uint32_t *retStorage,uint8_t *data,long sz,uint16_t arg4)

{
  DW sz_00;
  DW sz_01;
  far_t buf;
  uint32_t *allocRes;       /* stshAlloc_2's result */
  uint16_t sizeHi;          /* the size's high word, from BP */
  
  if ((*(uint16_t *)((uint8_t *)&(data) + 2)) == (long *)0x0 && (uint16_t)sz == 0) {
                    /* WARNING: Subroutine does not return */
    stExit(0x58);
  }
  buf.seg = (uint16_t)(uint8_t *)data;
  buf.ofs = (uint16_t)retStorage;
  sz_00.hi = (uint16_t)sz;
  sz_00.lo = (uint16_t)(*(uint16_t *)((uint8_t *)&(data) + 2));
  stshWriteFile(StshFile,buf,sz_00,0,0);
  sz_01.hi = sizeHi;
  sz_01.lo = (uint16_t)sz;
  allocRes = (uint32_t *)stshAlloc_2((long *)(*(uint16_t *)((uint8_t *)&(data) + 2)),sz_01)   /* hand fix: hidden return-storage pointer */;
  return allocRes;
}


/* 4b0a:0fd0 */

/* duplicate name, disambiguated by address order */

far_t * __cdecl16far stshStoreFile_2(far_t *retStorage,char *filename,uint16_t flag)

{
  far_t buf;
  DW sz;
  far_t handle;
  DW sz_00;
  long *retStorage2;
  far_t *pfVar1;
  uint16_t dxVal;         /* the value the image carries in DX */
  uint v;
  uint16_t diArg;           /* the value the image leaves in DI */
  uint16_t pbuf;
  void far *p;   /* buffer returned by stshAlloc(DX:AX) */
  long *plStack_c;
  uint16_t len;
  uint16_t lenHi;           /* the high word of the file length */
  
  retStorage2 =
       (long *)open_wait_unlock_and_disk((char *)retStorage,(char *)filename);
  if (-1 < (int)retStorage2) {
    plStack_c = filelength(retStorage2,diArg);
    len = (uint16_t)plStack_c;
    lenHi = dxVal;
    if ((*(uint8_t *)((uint8_t *)&(filename) + 2)) != '\0') {
      len = (int)plStack_c + 0xf;
      lenHi = dxVal + ((long *)0xfff0 < plStack_c);
    }
    sz_00.hi = diArg;
    sz_00.lo = lenHi;
    pfVar1 = (far_t *)stshAlloc_2((long *)len,sz_00);
    if (((int)lenHi < 0) || ((lenHi == 0 && (len < 0xc000)))) {
      p = stshAlloc(CONCAT22(lenHi,len));
    }
    else {
      p = stshAlloc(0xc000);
    }
    pbuf = ST_OFF(p);
    for (; len != 0 || lenHi != 0; len = len - v) {
      v = len;
      if ((-1 < (int)lenHi) && ((lenHi != 0 || (0xbfff < len)))) {
        v = 0xc000;
      }
      _fmemset(p, 0, v);
      read((int)retStorage2,p,v);
      buf.seg = ST_SEG(p);
      buf.ofs = pbuf;
      sz.hi = 0;
      sz.lo = v;
      stshWriteFile(StshFile,buf,sz,0,0);
      lenHi = lenHi - (len < v);
    }
    close((int)retStorage2);
    handle.seg = (uint16_t)plStack_c;
    handle.ofs = pbuf;
    stshFree(handle);
    return pfVar1;
  }
                    /* WARNING: Subroutine does not return */
  stExit(0x23);
}



/* 4b0a:10ea */

void __cdecl16far init_special_graphics(char *gfxBlock)

{
  far_t handle;
  
  if (*(int *)((char *)gfxBlock + 0x11) != 0 || *(int *)((char *)gfxBlock + 0x13) != 0) {
    handle.seg = *(uint16_t *)((char *)gfxBlock + 0x13);
    handle.ofs = *(uint16_t *)((char *)gfxBlock + 0x11);
    stshFree(handle);
    ((char *)gfxBlock + 0x13)[0] = '\0';
    ((char *)gfxBlock + 0x13)[1] = '\0';
    ((char *)gfxBlock + 0x11)[0] = '\0';
    ((char *)gfxBlock + 0x11)[1] = '\0';
  }
  return;
}



/* 4b0a:112d */

/* [R7] body shape: compute */

void __cdecl16far ovc20_compute1(char *gfxBlock,uint16_t arg2)

{
  
  (gfxBlock + 0x13)[0] = '\0';
  (gfxBlock + 0x13)[1] = '\0';
  (gfxBlock + 0x11)[0] = '\0';
  (gfxBlock + 0x11)[1] = '\0';
  return;
}



/* 4b0a:1150 */
void __cdecl16far init_ui_gfxes(void)

{
  far_t gfx;
  far_t gfx_00;
  far_t gfx_01;
  far_t gfx_02;
  far_t handle;
  far_t handle_00;
  far_t ptr;
  far_t handle_01;
  far_t hndl;
  far_t hndl_00;
  far_t hndl_01;
  char *palRes;             /* ovr_calcSeasonPalette's result */
  far_t far *pfVar2;
  void *pvVar3;
  uint16_t dxSeg;           /* the segment the image holds in DX at entry */
  uint16_t fontSeg;
  uint16_t i;
  uint16_t diArg;           /* the value the image leaves in DI */
  uint8_t palette;
  stg_tmp_t *gfxRec;
  stg_tmp_t *palRec;
  void *pvStack_6;
  uint16_t gfxSeg;
  
  handle.seg = Lbm_nwpanel1.seg;
  handle.ofs = Lbm_nwpanel1.ofs;
  palRec = stshLoadGfx(handle);
  palRes = (char *)calcSeasonPalette(palRec->cmap,dxSeg,&palette,_SS,(char)&palette,0);
  init_special_graphics((char *)CONCAT22(dxSeg,palRes));
  vgaSetPalette8bit(&palette,0);
  init_special_graphics((char *)CONCAT22(Lbm_nwpanel1.seg,Lbm_nwpanel1.ofs));
  handle_00.seg = specialColorsSeg;
  handle_00.ofs = (uint16_t)specialColorsOfs;
  gfxRec = stshLoadGfx(handle_00);
  memcpy((char *)SpecialColors,(char *)CONCAT13((char)(dxSeg >> 8),CONCAT12((char)dxSeg,gfxRec)),
         8);
  init_special_graphics((char *)CONCAT22(specialColorsSeg,specialColorsOfs));
  pvStack_6 = stshAlloc(0xfa0f);     /* prototyped; stshAlloc() is an `undefined` wrapper */
  /* 11e4..1205: stshAlloc returns a far pointer in DX:AX, and alignToSeg returns the segment of
     that buffer rounded up to a 16-byte boundary in DX (`mov di,dx`).  That segment is the
     destination of every fillRect/blit below, so dropping either half (the recovered code had
     `ptr.seg = dxSeg` and discarded alignToSeg's result) sent those writes to a garbage segment. */
  ptr.seg = (uint16_t)(((uint32_t)pvStack_6) >> 16);
  ptr.ofs = (uint16_t)pvStack_6;
  /* call the prototyped function rather than the unprototyped ovr_ wrapper: the wrapper's `undefined`
     return type loses the value, which left dxSeg at whatever AX happened to hold and sent every
     fillRect/blit below to a wild segment. */
  dxSeg = alignToSeg(ptr);
  gfxSeg = dxSeg;
  fontSeg = dxSeg;
  driver_fillRect(0,0,0x13f,199,0x0,dxSeg,0,0,0,0,0);
  gfx.seg = gamfont1Cut1Seg;
  gfx.ofs = (uint16_t)gamfont1Cut1Ofs;
  blitLoadRleGfx(gfx,far_from_u32((uint32_t)((ulong)dxSeg << 0x10)),0);
  init_special_graphics((char *)CONCAT22(gamfont1Cut1Seg,gamfont1Cut1Ofs));
  hndl.seg = diArg;
  hndl.ofs = dxSeg;
  Font03.ofs = (uint16_t)stshProcessFontSub((far_t far *)MK_FP(dxSeg,0),hndl,0);
  Font03.seg = fontSeg;
  driver_fillRect(0,0,0x13f,199,0x0,dxSeg,0,0,0,0,0);
  gfx_00.seg = davfontCut1Seg;
  gfx_00.ofs = (uint16_t)davfontCut1Ofs;
  blitLoadRleGfx(gfx_00,far_from_u32((uint32_t)((ulong)dxSeg << 0x10)),0);
  init_special_graphics((char *)CONCAT22(davfontCut1Seg,davfontCut1Ofs));
  hndl_00.seg = diArg;
  hndl_00.ofs = dxSeg;
  Font02.ofs = (uint16_t)stshProcessFontSub((far_t far *)MK_FP(dxSeg,0),hndl_00,0);
  Font02.seg = fontSeg;
  driver_fillRect(0,0,0x13f,199,0x0,dxSeg,0,0,0,0,0);
  gfx_01.seg = davfont2Cut1Seg;
  gfx_01.ofs = (uint16_t)davfont2Cut1Ofs;
  blitLoadRleGfx(gfx_01,far_from_u32((uint32_t)((ulong)dxSeg << 0x10)),0);
  init_special_graphics((char *)CONCAT22(davfont2Cut1Seg,davfont2Cut1Ofs));
  hndl_01.seg = diArg;
  hndl_01.ofs = dxSeg;
  pfVar2 = stshProcessFontSub((far_t far *)MK_FP(dxSeg,0),hndl_01,0);
  FontMain.ofs = (uint16_t)pfVar2;
  FontMain.seg = fontSeg;
  Font01.ofs = (uint16_t)pfVar2;
  Font01.seg = fontSeg;
  for (i = 0; (int)i < 4; i = i + 1) {
    driver_fillRect(0,0,0x11,0x11,0x0,dxSeg,0,0,0,0,0);
    gfx_02.seg = *(uint16_t near *)((int)&MiceCursors[0].seg + i * 4);
    gfx_02.ofs = ((far_t far *)MiceCursors + i)->ofs;
    blitLoadRleGfx(gfx_02,far_from_u32((uint32_t)((ulong)dxSeg << 0x10)),0);
    init_special_graphics
              ((char *)CONCAT22(*(uint16_t near *)((int)&MiceCursors[0].seg + i * 4),
                                (char *)((far_t far *)MiceCursors + i)->ofs));
    video_copyScreenTile(dxSeg,0,0);
    pvVar3 = stshAlloc(0x121);         /* prototyped, as above */
    *(uint16_t near *)((int)&MicePtrs.seg + i * 4) =(uint16_t)( pfVar2);
    ((far_t far *)&MicePtrs + i)->ofs = (uint16_t)pvVar3;
    memcpy((char *)CONCAT22(*(uint16_t near *)((int)&MicePtrs.seg + i * 4),
                            (char *)((far_t far *)&MicePtrs + i)->ofs),(char *)MiceSaveAreaVar,0x121);
  }
  handle_01.seg = gfxSeg;
  handle_01.ofs = (uint16_t)pvStack_6;
  stshFree(handle_01);
  return;
}


/* 4b0a:13d3 */
void __cdecl16far stshLoadAudioDrivers(bool grab)

{
  far_t far *pfVar1;
  uint16_t dxSeg;           /* the segment the image holds in DX at entry */
  far_t far *pfVar2;
  far_t far *bpArg;
  
  if (grab) {
    midpakAd.ofs = (uint16_t)stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0x6A),(char *)0x2410,(uint16_t)bpArg)
    ;
    midpakAd.seg = dxSeg;
    cmidpakComOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0x74),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    cmidpakComSeg = dxSeg;
    ibmsndComOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0x80),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    ibmsndComSeg = dxSeg;
    sblasterComOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0x8B),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    audioPlaceholder2.seg = 0;
    audioPlaceholder2.ofs = 0;
    sblasterComSeg = dxSeg;
    fibmbakComOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0x98),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    fibmbakComSeg = dxSeg;
    pfVar1 = stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0xA4),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg);
    sbproComOfs =(uint16_t)( pfVar1);
    sbproComSeg = dxSeg;
    sbproComCopyOfs =(uint16_t)( pfVar1);
    sbproComCopySeg = dxSeg;
    paudioComOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0xAE),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    sblasterComCopySeg = sblasterComSeg;
    sblasterComCopyOfs = sblasterComOfs;
    pfVar2 = sblasterComOfs;
    paudioComSeg =(uint16_t)( pfVar1);
    adlibComOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0xB9),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    adlibComSeg =(uint16_t)( pfVar2);
    adlibgComOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0xC3),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    audioPlaceholder3.seg = 0;
    audioPlaceholder3.ofs = 0;
    musDriver0Seg = 0;
    musDriver0Ofs = 0;
    adlibgComSeg =(uint16_t)( pfVar2);
    sbfmAdvOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0xCE),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    audioPlaceholder0.seg = 0;
    audioPlaceholder0.ofs = 0;
    audioPlaceholder1.seg = 0;
    audioPlaceholder1.ofs = 0;
    sbfmAdvSeg =(uint16_t)( pfVar2);
    sbp2fmAdvOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0xD7),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    sbp2fmAdvSeg =(uint16_t)( pfVar2);
    sbp1fmAdvOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0xE2),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    sbp1fmAdvSeg =(uint16_t)( pfVar2);
    pasfmAdvOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0xED),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    pasfmAdvSeg =(uint16_t)( pfVar2);
    pasoplAdvOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0xF7),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    pasoplAdvSeg =(uint16_t)( pfVar2);
    adlibAdvOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0x102),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    adlibAdvSeg =(uint16_t)( pfVar2);
    adlibgAdvOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0x10C),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    adlibgAdvSeg =(uint16_t)( pfVar2);
    mt32mpuAdvOfs =(uint16_t)( stshStoreFile_2((far_t *)(char *)(dgroupStrings_4802 + 0x117),(char *)MK_FP(0x2410, 0x1),(uint16_t)bpArg));
    mt32mpuAdvSeg =(uint16_t)( pfVar2);
  }
  else {
    midpakAd.ofs = (uint16_t)stshAllocStub();
    midpakAd.seg = dxSeg;
    cmidpakComOfs = stshAllocStub();
    cmidpakComSeg = dxSeg;
    ibmsndComOfs = stshAllocStub();
    ibmsndComSeg = dxSeg;
    sblasterComOfs = stshAllocStub();
    audioPlaceholder2.seg = 0;
    audioPlaceholder2.ofs = 0;
    sblasterComSeg = dxSeg;
    fibmbakComOfs = stshAllocStub();
    fibmbakComSeg = dxSeg;
    pfVar1 = stshAllocStub();
    sbproComOfs =(uint16_t)( pfVar1);
    sbproComSeg = dxSeg;
    sbproComCopyOfs =(uint16_t)( pfVar1);
    sbproComCopySeg = dxSeg;
    paudioComOfs = stshAllocStub();
    sblasterComCopySeg = sblasterComSeg;
    sblasterComCopyOfs = sblasterComOfs;
    pfVar2 = sblasterComOfs;
    paudioComSeg =(uint16_t)( pfVar1);
    adlibComOfs = stshAllocStub();
    adlibComSeg =(uint16_t)( pfVar2);
    adlibgComOfs = stshAllocStub();
    audioPlaceholder3.seg = 0;
    audioPlaceholder3.ofs = 0;
    musDriver0Seg = 0;
    musDriver0Ofs = 0;
    adlibgComSeg =(uint16_t)( pfVar2);
    sbfmAdvOfs = stshAllocStub();
    audioPlaceholder0.seg = 0;
    audioPlaceholder0.ofs = 0;
    audioPlaceholder1.seg = 0;
    audioPlaceholder1.ofs = 0;
    sbfmAdvSeg =(uint16_t)( pfVar2);
    sbp2fmAdvOfs = stshAllocStub();
    sbp2fmAdvSeg =(uint16_t)( pfVar2);
    sbp1fmAdvOfs = stshAllocStub();
    sbp1fmAdvSeg =(uint16_t)( pfVar2);
    pasfmAdvOfs = stshAllocStub();
    pasfmAdvSeg =(uint16_t)( pfVar2);
    pasoplAdvOfs = stshAllocStub();
    pasoplAdvSeg =(uint16_t)( pfVar2);
    adlibAdvOfs = stshAllocStub();
    adlibAdvSeg =(uint16_t)( pfVar2);
    adlibgAdvOfs = stshAllocStub();
    adlibgAdvSeg =(uint16_t)( pfVar2);
    mt32mpuAdvOfs = stshAllocStub();
    mt32mpuAdvSeg =(uint16_t)( pfVar2);
  }
  return;
}


/* 4b0a:1820 */

void __cdecl16far grabBldLbm(int16_t file_normal,int16_t file_ruin,uint16_t index,uint16_t arg4,uint16_t arg5)

{
  uint16_t segArg;
  stg_tmp_t *tg;
  far_t *pfVar1;
  cte_t *stored;
  uint16_t pg;
  uint16_t dxVal;         /* the value the image carries in DX */
  uint16_t ruinSeg;         /* DX from the first RLE conversion: the graphic's segment */
  uint16_t ruinSeg2;        /* DX from the second RLE conversion */
  int16_t diArg;
  uint32_t p;
  far_t pixels;
  far_t pixels_00;
  far_t pixels_01;
  far_t pixels_02;
  far_t pixels_03;
  far_t pixels_04;
  far_t pixels_05;
  far_t pixels_06;
  far_t pixels_07;
  far_t pixels_08;
  far_t pixels_09;
  far_t pixels_10;
  far_t pixels_11;
  far_t pixels_12;
  far_t pixels_13;
  far_t pixels_14;
  far_t pixels_15;
  far_t pixels_16;
  
  tg = grabLbmTR(file_normal);
  pixels.seg = 0;
  pixels.ofs = (tg->aptr).seg;
  pfVar1 = stshRleType2((far_t *)(&tg->aptr)->ofs,0,130,99,194,26,-1);
  asm { mov segArg,dx };
  BldGfxNormal[index * 3] = stsh_store(MK_FP(segArg,pfVar1));
  pixels_00.seg = 100;
  pixels_00.ofs = (tg->aptr).seg;
  pfVar1 = stshRleType2((far_t *)(&tg->aptr)->ofs,0,130,199,194,26,-1);
  asm { mov segArg,dx };
  BldGfxNormal[1 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
  pixels_01.seg = 200;
  pixels_01.ofs = (tg->aptr).seg;
  pfVar1 = stshRleType2((far_t *)(&tg->aptr)->ofs,0,130,299,194,26,-1);
  asm { mov segArg,dx };
  BldGfxNormal[2 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
  pixels_02.seg = 0;
  pixels_02.ofs = (tg->aptr).seg;
  pfVar1 = stshRleType2((far_t *)(&tg->aptr)->ofs,0,65,99,129,26,-1);
  asm { mov segArg,dx };
  BldGfxNormal[3 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
  pixels_03.seg = 100;
  pixels_03.ofs = (tg->aptr).seg;
  pfVar1 = stshRleType2((far_t *)(&tg->aptr)->ofs,0,65,199,129,26,-1);
  asm { mov segArg,dx };
  BldGfxNormal[4 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
  pixels_04.seg = 200;
  pixels_04.ofs = (tg->aptr).seg;
  pfVar1 = stshRleType2((far_t *)(&tg->aptr)->ofs,0,65,299,129,26,-1);
  asm { mov segArg,dx };
  BldGfxNormal[5 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
  pixels_05.seg = 0;
  pixels_05.ofs = (tg->aptr).seg;
  pfVar1 = stshRleType2((far_t *)(&tg->aptr)->ofs,0,0,99,64,26,-1);
  asm { mov segArg,dx };
  BldGfxNormal[6 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
  pixels_06.seg = 100;
  pixels_06.ofs = (tg->aptr).seg;
  pfVar1 = stshRleType2((far_t *)(&tg->aptr)->ofs,0,0,199,64,26,-1);
  asm { mov segArg,dx };
  BldGfxNormal[7 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
  pixels_07.seg = 200;
  pixels_07.ofs = (tg->aptr).seg;
  pfVar1 = stshRleType2((far_t *)(&tg->aptr)->ofs,0,0,299,64,26,-1);
  asm { mov segArg,dx };
  BldGfxNormal[8 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
  stgFreeTmp(tg,dxVal);
  if (file_ruin != 0) {
    pg = (uint16_t)grabLbmTR(file_ruin);
    pixels_08.seg = 0;
    pixels_08.ofs = *(uint *)(pg + 0x302);
    (*(uint16_t *)((uint8_t *)&(p))) = (uint16_t)stshRleType2((far_t *)MK_FP(_DS,(uint16_t)(*(uint16_t *)(pg + 0x300))),0,130,99,194,26,-1);
    asm { mov ruinSeg,dx };
    (*(uint16_t *)((uint8_t *)&(p) + 2)) = ruinSeg;
    BldGfxRuin[index * 3] = stsh_store(MK_FP(ruinSeg,(far_t *)p));
    pixels_09.seg = 100;
    pixels_09.ofs = *(uint16_t *)(pg + 0x302);
    pfVar1 = stshRleType2((far_t *)*(uint16_t *)(pg + 0x300),0,130,199,194,26,-1);
    asm { mov segArg,dx };
    BldGfxRuin[1 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
    pixels_10.seg = 200;
    pixels_10.ofs = *(uint16_t *)(pg + 0x302);
    pfVar1 = stshRleType2((far_t *)*(uint16_t *)(pg + 0x300),0,130,299,194,26,-1);
    asm { mov segArg,dx };
    BldGfxRuin[2 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
    pixels_11.seg = 0;
    pixels_11.ofs = *(uint *)(pg + 0x302);
    pfVar1 = stshRleType2((far_t *)*(uint16_t *)(pg + 0x300),0,65,99,129,26,-1);
    asm { mov segArg,dx };
    BldGfxRuin[3 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
    pixels_12.seg = 100;
    pixels_12.ofs = *(uint16_t *)(pg + 0x302);
    pfVar1 = stshRleType2((far_t *)*(uint16_t *)(pg + 0x300),0,65,199,129,26,-1);
    asm { mov segArg,dx };
    BldGfxRuin[4 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
    pixels_13.seg = 200;
    pixels_13.ofs = *(uint16_t *)(pg + 0x302);
    pfVar1 = stshRleType2((far_t *)*(uint16_t *)(pg + 0x300),0,65,299,129,26,-1);
    asm { mov segArg,dx };
    BldGfxRuin[5 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
    pixels_14.seg = 0;
    pixels_14.ofs = *(uint *)(pg + 0x302);
    pfVar1 = stshRleType2((far_t *)*(uint16_t *)(pg + 0x300),0,0,99,64,26,-1);
    asm { mov ruinSeg2,dx };
    BldGfxRuin[6 + index * 3] = stsh_store(MK_FP(ruinSeg2,pfVar1));
    pixels_15.seg = 100;
    pixels_15.ofs = *(uint16_t *)(pg + 0x302);
    pfVar1 = stshRleType2((far_t *)*(uint16_t *)(pg + 0x300),0,0,199,64,26,-1);
    asm { mov segArg,dx };
    BldGfxRuin[7 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
    pixels_16.seg = 200;
    pixels_16.ofs = *(uint16_t *)(pg + 0x302);
    pfVar1 = stshRleType2((far_t *)*(uint16_t *)(pg + 0x300),0,0,299,64,26,-1);
    asm { mov segArg,dx };
    BldGfxRuin[8 + index * 3] = stsh_store(MK_FP(segArg,pfVar1));
    stgFreeTmp((stg_tmp_t *)pg,ruinSeg);
  }
  return;
}


