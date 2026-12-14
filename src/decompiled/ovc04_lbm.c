/*
 * ovc04_lbm.c - IFF ILBM / PBM picture loader.
 * original: 30e6:0000 - 30e6:07b3 (3 functions)
 *
 * grabLbm reads an IFF FORM (PBM or ILBM) from a stash file into a stg_tmp_t: the palette
 * (scaled to 6-bit VGA values) and a 320x200 chunky pixel buffer, aligned to a paragraph.
 */
#include "recovered.h"

#define SCREEN_W        320
#define SCREEN_H        200
#define LBM_POOL_SIZE   0xFA00u         /* 320 x 200 pixels */
#define LBM_CMAP_SIZE   0x300           /* 256 RGB triplets */
#define LBM_BMHD_SIZE   20
#define LBM_MSK_HAS_MASK 1              /* BMHD masking: an extra mask plane per row */

/* stg_tmp_t keeps its two buffers as far_t; view one as the far pointer it holds. */
#define FAR_PTR(f)      (*(char far * far *)&(f))
/* The ovc01 blitters take far_t arguments; view a far pointer as one. */
#define AS_FAR_T(p)     (*(far_t *)&(p))


/* 30e6:0000 */

/* Round a far pointer up to the next paragraph and normalise it to offset 0. */
void far *alignToSeg(void far *p)
{
  unsigned seg;
  unsigned ofs;

  seg = FP_SEG(p);
  ofs = FP_OFF(p);
  if (ofs & 0xF) {
    seg++;
    ofs &= 0xFFF0;
  }
  seg += ofs >> 4;
  return MK_FP(seg, 0);
}


/* 30e6:0024 */

/* Decode the BODY chunk `body` into dst's 320x200 pixel pool, which is allocated here.  The
   picture is placed with its left edge at screen column `x` (negative clips) and row `y` of the
   picture at the top.  An uncompressed or bit-plane picture goes through a line buffer; a full
   width compressed 8-bit PBM is unpacked straight into the pool. */
void lbm_decode_body(unsigned char isIlbm, unsigned char compression, unsigned char nplanes,
                     unsigned char masking, char huge *body, stg_tmp_t far *dst, int x, int y,
                     unsigned w, unsigned h)
{
  long consumed;
  unsigned n;
  char far *line;
  char far *chunky;
  char far *src;
  char far *out;
  unsigned rowBytes;
  unsigned npixels;
  unsigned xofs;
  int row;
  unsigned lineLen;

  FAR_PTR(dst->bptr) = stshAlloc(LBM_POOL_SIZE + 0xF);
  FAR_PTR(dst->aptr) = alignToSeg(FAR_PTR(dst->bptr));
  _fmemset(FAR_PTR(dst->aptr), 0, LBM_POOL_SIZE);
  out = FAR_PTR(dst->aptr);

  if (compression != 0 && !isIlbm && x == 0 && y == 0 && w <= SCREEN_W && nplanes == 8) {
    src = body;
    if (h > SCREEN_H) {
      h = SCREEN_H;
    }
    for (row = 0; row < h; row++) {
      src = mkp(src + unrle((unsigned char far *)src, (unsigned char far *)out, SCREEN_W));
      out += SCREEN_W;
    }
    return;
  }

  consumed = 0;
  if (isIlbm) {
    rowBytes = ((w + 15) >> 4) * 2;
    lineLen = rowBytes * nplanes;
    if (isIlbm && (masking & LBM_MSK_HAS_MASK)) {
      lineLen += rowBytes;
    }
  } else {
    rowBytes = w;
    lineLen = w;
  }
  line = stshAlloc(lineLen + 0x80);
  chunky = stshAlloc(lineLen + 0x80);
  if (DebugVerbose) {
    printf("N %d W %u s %u \r", isIlbm, rowBytes, lineLen);
    biosReadKey();
  }
  if (x < 0) {
    out += -x;
    npixels = x + SCREEN_W;
    xofs = 0;
  } else {
    npixels = SCREEN_W;
    xofs = x;
  }
  if (npixels + xofs > w) {
    npixels = w - xofs;
  }
  if (npixels == 0) {
    return;                     /* the original leaks line and chunky here */
  }
  for (row = 0; row < h && row - y <= SCREEN_H - 1; row++) {
    src = body + consumed;
    if (!compression) {
      _fmemmove(line, src, lineLen);
      n = lineLen;
    } else {
      n = unrle((unsigned char far *)src, (unsigned char far *)line, lineLen);
    }
    consumed += n;
    if (row - y < 0) {
      continue;
    }
    if (isIlbm) {
      if (xofs == 0) {
        lbm_combine_bitplanes(AS_FAR_T(line), AS_FAR_T(out), npixels, nplanes, rowBytes);
      } else {
        lbm_combine_bitplanes(AS_FAR_T(line), AS_FAR_T(chunky), w, nplanes, rowBytes);
        _fmemmove(out, chunky + xofs, npixels);
      }
    } else {
      _fmemmove(out, line + xofs, npixels);
    }
    out += SCREEN_W;
  }
  stshFree(line);
  stshFree(chunky);
}


/* 30e6:0321 */

/* Load the IFF picture in stash file `file_id`, placed at (x, y) (see lbm_decode_body).  Exits
   the game when the file is missing or malformed. */
stg_tmp_t far *grabLbm(int file_id, int x, int y)
{
  unsigned long idForm;
  unsigned long idIlbm;
  unsigned long idBmhd;
  unsigned long idBody;
  unsigned long idCmap;
  unsigned long idPbm;
  char far *body;
  unsigned long id;
  long chunkSize;
  long len;
  unsigned char isIlbm;
  unsigned char foundBmhd;
  stg_tmp_t far *dst;
  unsigned w;
  unsigned h;
  lbm_bmhd_t hd;
  unsigned char cmap[LBM_CMAP_SIZE];
  int fd;
  unsigned i;

  idForm = IdFORM;
  idIlbm = IdILBM;
  idBmhd = IdBMHD;
  idBody = IdBODY;
  idCmap = IdCMAP;
  idPbm = IdPBM_;
  fd = stshOpen(file_id);
  if (fd < 0) {
    stExit(0x16);
  }
  dst = stshAlloc(sizeof(stg_tmp_t));
  _fmemset(dst, 0, sizeof(stg_tmp_t));
  if (stshRead(fd, &id, 4) != 0 || id != idForm) {
    goto bad_file;
  }
  foundBmhd = 0;
  stshRead(fd, &chunkSize, 4);
  stshRead(fd, &id, 4);
  if (id == idPbm) {
    isIlbm = 0;
  } else if (id == idIlbm) {
    isIlbm = 1;
  } else {
    goto bad_file;
  }
  for (;;) {
    if (stshRead(fd, &id, 4) != 0) {
      break;
    }
    if (id == idBmhd) {
      foundBmhd = 1;
      if (stshRead(fd, &len, 4) != 0) {
        break;
      }
      len = swapBytes32(len);
      if (len != LBM_BMHD_SIZE) {
        break;
      }
      if (stshRead(fd, &hd, LBM_BMHD_SIZE) != 0) {
        break;
      }
      w = swapBytes16(hd.w);
      h = swapBytes16(hd.h);
    } else if (id == idCmap) {
      stshRead(fd, &len, 4);
      len = swapBytes32(len);
      chunkSize = len;
      if (chunkSize & 1) {
        chunkSize++;
      }
      if (chunkSize >= LBM_CMAP_SIZE) {
        stshRead(fd, cmap, LBM_CMAP_SIZE);
        if (chunkSize > LBM_CMAP_SIZE) {
          /* the original took stshTell's result as an int */
          stshSeek(fd, (int)stshTell(fd) + chunkSize - LBM_CMAP_SIZE);
        }
      } else if (chunkSize > 0) {
        stshRead(fd, cmap, chunkSize);
      }
      for (i = 0; i < (len <= LBM_CMAP_SIZE ? len : (long)LBM_CMAP_SIZE); i++) {
        dst->cmap[i] = cmap[i] >> 2;
      }
    } else if (id == idBody) {
      if (!foundBmhd) {
        break;
      }
      stshRead(fd, &len, 4);
      len = swapBytes32(len);
      chunkSize = len;
      if (chunkSize & 1) {
        chunkSize++;
      }
      body = stshAlloc(chunkSize);
      stshRead(fd, body, chunkSize);
      stshClose(fd);
      lbm_decode_body(isIlbm, hd.enc, hd.nplanes, hd.mask, body, dst, x, y, w, h);
      stshFree(body);
      return dst;
    } else {
      /* skip an unknown chunk */
      stshRead(fd, &chunkSize, 4);
      chunkSize = swapBytes32(chunkSize);
      if (chunkSize & 1) {
        chunkSize++;
      }
      stshSeek(fd, (int)stshTell(fd) + chunkSize);
    }
  }

bad_file:
  if (FAR_PTR(dst->bptr) != 0) {
    stshFree(FAR_PTR(dst->bptr));
  }
  stshClose(fd);
  stshFree(dst);
  printf("Filename %d %s  \r", file_id, StshNames[file_id]);
  biosReadKey();
  stExit(0xD);
  return 0;
}
