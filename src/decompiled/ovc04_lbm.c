/*
 * ovc04_lbm.c - recovered from STRONG.EXE
 * memory block: OVC04_lbm.c
 * range: 30e6:0000 - 30e6:081f
 * functions: 4
 */
#include "recovered.h"


/* 30e6:0000 */

/* Aligns pointer up to 16 bytes */

uint16_t __cdecl16far alignToSeg(far_t ptr)

{
  /* 30e6:0000, instruction for instruction:

       0005 mov si,[bp+8]   ; segment
       0008 mov di,[bp+6]   ; offset
       000b test di,0xf / je  ; already aligned
       0011 inc si / 0012 and di,0xfff0
       0015 mov ax,di / 0017 shr ax,4 / 001a add si,ax
       001c mov dx,si       ; the new segment is the RESULT

     i.e. round the far pointer up to the next 16-byte boundary and return the segment.  The
     recovered body was `return 0`, and the original leaves the value in DX (callers do
     `mov di,dx`), which is why the one caller's result looked like it could be dropped. */
  uint16_t seg;
  uint16_t ofs;

  seg = ptr.seg;
  ofs = ptr.ofs;
  if ((ofs & 0xf) != 0) {
    seg = seg + 1;
    ofs = ofs & 0xfff0;
  }
  return seg + (ofs >> 4);
}



/* 30e6:0001 */

uint16_t __cdecl16far sub_OVC04_0001()

{
  return 0;
}



/* 30e6:0024 */
void __cdecl16far
lbm_decode_body(lbm_type_t format,int8_t encoding,uint8_t nplanes,uint8_t mask,far_t src,
               stg_tmp_t *dst,int16_t sx,int16_t sy,int16_t w,int16_t h)

{
  long lVar1;
  far_t dst_00;
  far_t dst_01;
  far_t src_00;
  far_t dst_02;
  far_t dst_03;
  far_t ptr;
  far_t poolBlk;            /* the freshly allocated 0xfa0f pool, before alignment */
  far_t handle;
  far_t handle_00;
  far_t padBase;
  far_t padOfs;
  uint16_t poolSeg;         /* the segment alignToSeg returned for the pool */
  uint16_t srcSeg;          /* dst->aptr.seg: the aligned 64 KB pool segment */
  uint16_t written;
  uint32_t *retStorage;
  uint16_t t;
  uint16_t siArg;           /* the value the image leaves in SI */
  uint col;                 /* the plane column being combined */
  int16_t y;
  uint16_t diArg;           /* the value the image leaves in DI */
  word len;
  uint16_t dseg;
  uint16_t padOfsVal;       /* the pad base offset carried across rows */
  uint32_t buf;
  far_t dstline;
  far_t bsrcline;
  char *srcline;
  char formatFlag;          /* non-zero for the bit-plane path */
  far_t src_01;
  far_t src_02;
  undefined1 lineSegLo;     /* (undefined1)dstline.seg */
  undefined1 lineSegHi;     /* (undefined1)(dstline.seg >> 8) */
  uint16_t unrleFlag;       /* 0, or 0x1000 when verbose */
  uint16_t x;
  uint16_t npixels;
  uint16_t plane_sz;
  uint16_t dst_ofs;
  uint16_t src_ofs;
  uint16_t src_seg;
  uint16_t pdst;
  uint16_t ofs_inc;
  uint16_t src_ofsS;
  uint16_t src_segS;
  uint16_t dst_seg;
  
  /* 30e6:002c..0091, instruction for instruction.  The pool slots are written through the DST
     far pointer argument ([bp+0x12]), which is the 0x308-byte stg_tmp_t grabLbm allocates:
     aptr at +0x300/+0x302 and bptr at +0x304/+0x306.

       0039 les bx,[bp+0x12] / mov es:[bx+0x306],dx / mov es:[bx+0x304],ax  ; bptr = stshAlloc()
       0046 les bx,[bp+0x12] / push es:[bx+0x306] / push es:[bx+0x304]
       0053 push cs / call alignToSeg                                       ; DX = aligned segment
       005a les bx,[bp+0x12] / mov es:[bx+0x302],dx / mov es:[bx+0x300],ax  ; aptr = {0, aligned}
       0067 push 0xfa00 / push 0 / les bx,[bp+0x12] / push es:[bx+0x302] / push es:[bx+0x300]
       0079 lcall _fmemset

     The recovered form used `src.seg` as a DS-relative offset base, so it stored into DGROUP at
     DS:src.seg+0x300..0x306 and then zeroed 64000 bytes at a far address built from those
     DGROUP bytes - a wild 64 KB write that is what corrupted DS/SS past the first grabLbm.
     The two destination stores were also swapped: 0x302 (aptr.seg) takes the aligned segment
     and 0x300 (aptr.ofs) takes AX, which alignToSeg always leaves 0. */
  buf = (uint32_t)stshAlloc(0xfa0f);
  poolBlk.seg = (uint16_t)(buf >> 16);
  poolBlk.ofs = (uint16_t)buf;
  ((stg_tmp_t far *)dst)->bptr = poolBlk;
  ptr = poolBlk;
  poolSeg = alignToSeg(ptr);
  ((stg_tmp_t far *)dst)->aptr.seg = poolSeg;
  ((stg_tmp_t far *)dst)->aptr.ofs = 0;
  _fmemset(MK_FP(((stg_tmp_t far *)dst)->aptr.seg,((stg_tmp_t far *)dst)->aptr.ofs), 0, 0xfa00);
  srcSeg = ((stg_tmp_t far *)dst)->aptr.seg;
  dst_ofs = ((stg_tmp_t far *)dst)->aptr.ofs;
  if (((((format == LBM_PBM) || (formatFlag != '\0')) || ((*(uint16_t *)((uint8_t *)&(dst) + 2)) != 0)) ||
      ((sx != 0 || (0x140 < (uint)sy)))) || (encoding != '\b')) {
    if (formatFlag == '\0') {
      plane_sz = sy;
      lVar1 = CONCAT22(dst_ofs,sy);
    }
    else {
      plane_sz = (sy + 0xfU >> 4) * 2;
      lVar1 = (long)(int)plane_sz * (long)(int)(uint)(byte)encoding;
      if ((formatFlag != '\0') && ((nplanes & 1) != 0)) {
        lVar1 = CONCAT22((int)((ulong)lVar1 >> 0x10),(int)lVar1 + plane_sz);
      }
    }
    dstline.seg = (uint16_t)((ulong)lVar1 >> 0x10);
    len = (word)lVar1;
    dstline.ofs = (uint16_t)stshAlloc((ulong)(len + 0x80));
    unrleFlag = 0;
    padOfsVal = 0x2337;
    bsrcline.seg = dstline.seg;
    bsrcline.ofs = (uint16_t)stshAlloc((ulong)(len + 0x80));
    if (DebugVerbose != false) {
      printf("N %d W %u s %u \r");
      unrleFlag = 0x1000;
      padOfsVal = 0x22a6;
      biosReadKey();
    }
    if ((long)dst < 0) {
      dst_ofs = dst_ofs - (*(uint16_t *)((uint8_t *)&(dst) + 2));
      npixels = (*(uint16_t *)((uint8_t *)&(dst) + 2)) + 0x140;
      x = 0;
    }
    else {
      npixels = 0x140;
      x = (*(uint16_t *)((uint8_t *)&(dst) + 2));
    }
    if ((uint)sy < npixels + x) {
      npixels = sy - x;
    }
    if (npixels != 0) {
      for (y = 0; ((uint)y < (uint)w && (y - sx < 200)); y = y + 1) {
        padBase.seg = siArg;
        padBase.ofs = padOfsVal;
        padOfs.seg = x;
        padOfs.ofs = siArg;
        *(far_t far *)&srcline = PADD_at_(padBase,padOfs);   /* hand fix: PADD_at_ returns a far_t struct; assign the 4 bytes through the pointer */
        lineSegLo = (undefined1)dstline.seg;
        lineSegHi = (undefined1)(dstline.seg >> 8);
        if (format == LBM_PBM) {
          padOfsVal = 0x1000;
          _fmemmove((char far *)MK_FP(dstline.seg,dstline.ofs),srcline,len);
        }
        else {
          padOfsVal = 0x22a6;
          (*(uint8_t *)((uint8_t *)&(dst_02.seg))) = lineSegLo;
          dst_02.ofs = dstline.ofs;
          (*(uint8_t *)((uint8_t *)&(dst_02.seg) + 1)) = lineSegHi;
          unrle(far_from_u32((uint32_t)(srcline)),dst_02,len,lineSegLo,unrleFlag);
        }
        if (sx <= y) {
          if (formatFlag == '\0') {
            padOfsVal = 0x1000;
            _fmemmove((char far *)MK_FP(srcSeg,dst_ofs),
                      (char *)CONCAT13(lineSegHi,CONCAT12(lineSegLo,dstline.ofs + x)),npixels);
          }
          else if (x == 0) {
            src_01.seg = dstline.seg;
            src_01.ofs = dstline.ofs;
            padOfsVal = 0x22a6;
            dst_00.seg = srcSeg;
            dst_00.ofs = dst_ofs;
            lbm_combine_bitplanes(src_01,dst_00,npixels,encoding,plane_sz,encoding);
          }
          else {
            src_02.seg = dstline.seg;
            src_02.ofs = dstline.ofs;
            dst_01.seg = bsrcline.seg;
            dst_01.ofs = bsrcline.ofs;
            lbm_combine_bitplanes(src_02,dst_01,sy,encoding,plane_sz,encoding);
            padOfsVal = 0x1000;
            _fmemmove((char far *)MK_FP(srcSeg,dst_ofs),
                      (char *)CONCAT13((char)(bsrcline.seg >> 8),
                                       CONCAT12((char)bsrcline.seg,bsrcline.ofs + x)),npixels);
          }
          dst_ofs = dst_ofs + 0x140;
        }
      }
      handle.seg = dstline.seg;
      handle.ofs = dstline.ofs;
      stshFree(handle);
      handle_00.seg = bsrcline.seg;
      handle_00.ofs = bsrcline.ofs;
      stshFree(handle_00);
    }
  }
  else {
    src_seg = src.ofs;
    src_ofs = mask;
    if (200 < (uint)w) {
      w = 200;
    }
    for (col = 0; col < (uint)w; col = col + 1) {
      src_00.seg = src_seg;
      src_00.ofs = src_ofs;
      dst_03.seg = srcSeg;
      dst_03.ofs = dst_ofs;
      written = unrle(src_00,dst_03,0x140,(char)dst_ofs,0);
      retStorage = (uint32_t *)(src_ofs + written);
      src_ofs = (uint16_t)mkp(retStorage,src_seg,diArg);
      dst_ofs = dst_ofs + 0x140;
      src_seg = (uint16_t)retStorage;
    }
  }
  return;
}


/* 30e6:0321 */
stg_tmp_t far * __cdecl16far grabLbm(int16_t file_id,int16_t x,int16_t y)

{
  far_t handle;
  far_t handle_00;
  far_t handle_01;
  bool foundBmhd;           /* set once the BMHD chunk was seen */
  uint16_t formHi;
  uint16_t ilbmLo;
  uint16_t ilbmHi;
  uint16_t bmhdLo;
  uint16_t bmhdHi;
  uint16_t bodyLo;
  uint16_t bodyHi;
  uint16_t cmapLo;
  uint16_t cmapHi;
  uint16_t pbmLo;
  uint16_t pbmHi;
  uint16_t fid;
  int readRes;              /* ovr_stshRead's result */
  void *pvVar14;
  uint32_t *be4First;       /* the first ovr_be4's result, tested against the IFF size */
  uint32_t *tell1;          /* ovr_stshTell before the first seek */
  uint32_t *chunkSize;      /* ovr_be4's chunk length for the body */
  uint32_t *tell2;          /* ovr_stshTell before the second seek */
  uint32_t *remLo;          /* the low word of the clamped remainder */
  uint16_t formLo;          /* IdFORM's low word, the first guard */
  uint16_t chunkHi;         /* the chunk's high word / carry source */
  uint16_t seekHi;          /* the high word of the seek offset */
  uint16_t remHi;           /* the high word of the clamped remainder */
  uint16_t i;
  uint16_t diArg;           /* the value the image leaves in DI */
  bool carry;
  stg_tmp_t far *dst;
  uint32_t remain;
  uint32_t cmszB;
  far_t src;
  uint8_t cmap [768];
  lbm_bmhd_t hd;
  uint16_t h;
  uint16_t w;
  lbm_type_t lbm_type;
  uint32_t sz;
  uint32_t chnk_sz;
  DW tmp;
  
  pbmHi = IdPBM_.hi;
  pbmLo = IdPBM_.lo;
  cmapHi = IdCMAP.hi;
  cmapLo = IdCMAP.lo;
  bodyHi = IdBODY.hi;
  bodyLo = IdBODY.lo;
  bmhdHi = IdBMHD.hi;
  bmhdLo = IdBMHD.lo;
  ilbmHi = IdILBM.hi;
  ilbmLo = IdILBM.lo;
  formHi = IdFORM.hi;
  formHi = IdFORM.lo;
  fid = stshOpen(file_id);
  if ((int)fid < 0) {
                    /* WARNING: Subroutine does not return */
    stExit(0x16);
  }
  dst = stshAlloc(0x308);
  _fmemset(dst, 0, 0x308);
  remain = stshRead(fid,&tmp,4);
  if ((((int)remain == 0 && (*(uint16_t *)((uint8_t *)&(remain) + 2)) == (stg_tmp_t *)0x0) && (tmp.hi == formHi)) &&
     (tmp.lo == formLo)) {
    foundBmhd = false;
    stshRead(fid,&chnk_sz,4);
    stshRead(fid,&tmp,4);
    formHi = tmp.lo;
    if (((tmp.hi == pbmHi) && (tmp.lo == pbmLo)) || ((tmp.hi == ilbmHi && (tmp.lo == ilbmLo)))) {
      while (readRes = stshRead(fid,&tmp,4), readRes == 0 && formHi == 0) {
        if ((tmp.hi == bmhdHi) && (tmp.lo == bmhdLo)) {
          foundBmhd = true;
          formHi = tmp.lo;
          readRes = stshRead(fid,&sz,4);
          if ((readRes != 0 || formHi != 0) ||
             (((be4First = be4((uint32_t *)sz,CONCAT22(diArg,(*(uint16_t *)((uint8_t *)&(sz) + 2)))), formHi != 0 ||
               (be4First != (uint32_t *)((byte *)__C0_ASM_CopyRight + 0x10))) ||
              (readRes = stshRead(fid,&hd,0x14), readRes != 0 || formHi != 0)))) break;
          w = be2(hd.w);
          h = be2(hd.h);
          (*(uint16_t *)((uint8_t *)&(sz) + 2)) = 0;
          (*(uint16_t *)((uint8_t *)&(sz))) = (uint16_t)(uint32_t *)((byte *)__C0_ASM_CopyRight + 0x10);
        }
        else if ((tmp.hi == cmapHi) && (tmp.lo == cmapLo)) {
          (*(uint16_t *)((uint8_t *)&(cmszB) + 2)) = tmp.lo;
          stshRead(fid,&sz,4);
          (*(uint16_t *)((uint8_t *)&(cmszB))) = be4((uint32_t *)sz,CONCAT22(diArg,(*(uint16_t *)((uint8_t *)&(sz) + 2))));
          (*(uint16_t *)((uint8_t *)&(chnk_sz))) = (uint16_t)(uint32_t *)cmszB;
          (*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) = (*(uint16_t *)((uint8_t *)&(cmszB) + 2));
          if (((uint)(uint32_t *)cmszB & 1) != 0) {
            (*(uint16_t *)((uint8_t *)&(chnk_sz))) = (uint16_t)(uint32_t *)((int)(uint32_t *)cmszB + 1);
            (*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) = (*(uint16_t *)((uint8_t *)&(cmszB) + 2)) + ((uint32_t *)0xfffe < (uint32_t *)cmszB);
          }
          if (((int)(*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) < 0) ||
             (((*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) == 0 && ((uint32_t *)chnk_sz < (char *)0x300)))) {
            if ((-1 < (int)(*(uint16_t *)((uint8_t *)&(chnk_sz) + 2))) &&
               ((0 < (int)(*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) || ((uint32_t *)chnk_sz != (uint32_t *)0x0)))) {
              stshRead(fid,&cmap,(uint16_t)chnk_sz);
            }
          }
          else {
            stshRead(fid,&cmap,0x300);
            if ((-1 < (int)(*(uint16_t *)((uint8_t *)&(chnk_sz) + 2))) &&
               ((0 < (int)(*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) || ((char *)0x300 < (uint32_t *)chnk_sz))))
            {
              tell1 = stshTell((uint32_t *)fid,diArg);
              stshSeek(fid,(long)CONCAT22(((int)tell1 >> 0xf) + (*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) +
                                              (uint)CARRY2((uint)tell1,(uint)(uint32_t *)chnk_sz)
                                              + -1 + (uint)(" \r" < (char *)((int)tell1 +
                                                                            (int)(uint32_t *)chnk_sz
                                                                            )),
                                              (char *)((int)tell1 + (int)(uint32_t *)chnk_sz) +
                                              -0x300));
            }
          }
          i = 0;
          while( true ) {
            if ((0 < (int)(*(uint16_t *)((uint8_t *)&(cmszB) + 2))) ||
               ((remLo = (uint32_t *)cmszB, remHi = (*(uint16_t *)((uint8_t *)&(cmszB) + 2)), (*(uint16_t *)((uint8_t *)&(cmszB) + 2)) == 0 &&
                ((char *)0x300 < (uint32_t *)cmszB)))) {
              remLo = (uint32_t *)((char *)0x300);
              remHi = 0;
            }
            if (((int)remHi < 1) &&
               (((*(uint16_t *)((uint8_t *)&(sz))) = (uint16_t)(uint32_t *)cmszB, (*(uint16_t *)((uint8_t *)&(sz) + 2)) = (*(uint16_t *)((uint8_t *)&(cmszB) + 2)), remHi != 0 || (remLo <= i)
                ))) break;
            ((stg_tmp_t far *)dst)->cmap[i] = (uint8_t)((int)(uint)cmap[i] >> 2);
            i = i + 1;
          }
        }
        else {
          if ((tmp.hi == bodyHi) && (tmp.lo == bodyLo)) {
            if (foundBmhd) {
              stshRead(fid,&sz,4);
              chunkSize = be4((uint32_t *)sz,CONCAT22(diArg,(*(uint16_t *)((uint8_t *)&(sz) + 2))));
              (*(uint16_t *)((uint8_t *)&(chnk_sz))) = (uint16_t)chunkSize;
              (*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) = tmp.lo;
              if (((uint)chunkSize & 1) != 0) {
                (*(uint16_t *)((uint8_t *)&(chnk_sz))) = (uint16_t)(uint32_t *)((int)chunkSize + 1);
                (*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) = tmp.lo + ((uint32_t *)0xfffe < chunkSize);
              }
              pvVar14 = stshAlloc((uint32_t)CONCAT22((*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)),(uint32_t *)chnk_sz));
              stshRead(fid,pvVar14,chnk_sz);
              stshClose(fid);
              src.seg = ST_SEG(dst);
              src.ofs = (uint16_t)chunkSize;
              lbm_decode_body(hd.enc,hd.nplanes,hd.mask,(uint8_t)pvVar14,src,
                              (stg_tmp_t far *)dst,y,w,h,diArg);
              handle.seg = (uint16_t)chunkSize;
              handle.ofs = (uint16_t)pvVar14;
              stshFree(handle);
              return dst;
            }
            break;
          }
          chunkHi = tmp.lo;
          stshRead(fid,&chnk_sz,4);
          (*(uint16_t *)((uint8_t *)&(chnk_sz))) = be4((uint32_t *)chnk_sz,CONCAT22(diArg,(*(uint16_t *)((uint8_t *)&(chnk_sz) + 2))));
          (*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) = chunkHi;
          if (((uint)(uint32_t *)chnk_sz & 1) != 0) {
            carry = (uint32_t *)0xfffe < (uint32_t *)chnk_sz;
            (*(uint16_t *)((uint8_t *)&(chnk_sz))) = (uint16_t)(uint32_t *)((int)(uint32_t *)chnk_sz + 1);
            (*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) = chunkHi + carry;
          }
          tell2 = stshTell((uint32_t *)fid,diArg);
          seekHi = ((int)tell2 >> 0xf) + (*(uint16_t *)((uint8_t *)&(chnk_sz) + 2)) +
                   (uint)CARRY2((uint)tell2,(uint)(uint32_t *)chnk_sz);
          stshSeek(fid,CONCAT22(seekHi,(int)tell2 + (int)(uint32_t *)chnk_sz));
        }
      }
    }
  }
                    /* free the pixels pointer at the end */
  if ((&((stg_tmp_t far *)dst)->bptr)->ofs != 0 || (((stg_tmp_t far *)dst)->bptr).seg != 0) {
    handle_00.seg = (((stg_tmp_t far *)dst)->bptr).seg;
    handle_00.ofs = (&((stg_tmp_t far *)dst)->bptr)->ofs;
    stshFree(handle_00);
  }
  stshClose(fid);
  handle_01.seg = ST_SEG(dst);
  handle_01.ofs = ST_OFF(dst);
  stshFree(handle_01);
  printf("Filename %d %s  \r");
  biosReadKey();
                    /* WARNING: Subroutine does not return */
  stExit(0xd);
}

