/*
 * ovc44_strong_dat.c - setting up the resource stash STRONG.DAT: the record table, the record
 * stubs, and the cutting of the mouse cursors, the time-of-day dial and the building graphics.
 * original: 6ffe:0000 - 6ffe:7545 (5 functions)
 *
 * init_assets runs in one of two modes.  With `updateFile` set (the debug "grab" pass) every
 * image is cut from its LBM, appended to a new STRONG.DAT and the record table is written at the
 * end; otherwise the table is read from STRONG.DAT and every image only gets a record stub
 * (stshAllocStub), in the same order, which the table read from disk already describes.
 */
#include "recovered.h"

#define STSH_MAX_RECORDS    0xd93
#define STSH_TABLE_SIZE     0x11d0fL    /* STSH_MAX_RECORDS records of sizeof(cte_t) */

/* The record table, its running copy (the next free record) and the running end of the file. */
#define STSH_TABLE          (*(cte_t huge * far *)&StshCtPtr)
#define STSH_NEXT           FAR_T_AS(cte_t, StshCtPtrCopy)
#define STSH_CT_OFS         (*(long far *)&StshCtOfs)

/* The building graphics: per building row three cuts (left, middle, right) of the normal and
   of the ruined building, and three flags. */
typedef struct bldrow { void far *cut[3]; } bldrow_t;
#define BLD_NORMAL(row, col)  ((bldrow_t far *)BldGfxNormal)[row].cut[col]
#define BLD_RUIN(row, col)    ((bldrow_t far *)BldGfxRuin)[row].cut[col]
#define BLD_FLAGS(row, col)   BldFlags[(row) * 3 + (col)]

/* The other image tables filled here. */
#define MOUSE_CURSORS       ((void far * far *)MiceCursors)
#define BIGCOMP_GFX         ((void far * far *)&LbmBigcomp50x42)   /* the 8 big compass frames */
#define ANIM_FRAMES         ((void far * far *)&blitFrameOfs)      /* 6 panel animation frames */
#define TIME_OF_DAY_GFX     ((void far * far *)timeOfDayGfx)
#define ANIM_SEQ(k)         (((void far * far * far *)AnimSeqPtr)[k])

#define PIXELS(lbm)         FAR_T_AS(unsigned char, (lbm)->aptr)


/* 6ffe:0000 */

/* Hand out the next free record of the table as a stub: no data, not on the LRU list. */
void far *stshAllocStub(void)
{
  cte_t far *rec;

  if (StshCount < STSH_MAX_RECORDS) {
    rec = STSH_NEXT;
  } else {
    stExit(0x24);
  }
  StshCount++;
  STSH_NEXT = mkp(STSH_NEXT + 1);
  rec->data = 0;
  rec->prev = 0;
  rec->next = 0;
  return rec;
}


/* 6ffe:009b */

/* Ten stubs for the building cells BLD_NORMAL[index][0..9], i.e. the rows index..index+2 and
   the first cell of row index+3 (the image addresses them as one run of cells). */
void stshTR_S_stubify0(int index)
{
  BLD_NORMAL(index, 0) = stshAllocStub();
  BLD_NORMAL(index, 1) = stshAllocStub();
  BLD_NORMAL(index, 2) = stshAllocStub();
  BLD_NORMAL(index, 3) = stshAllocStub();
  BLD_NORMAL(index, 4) = stshAllocStub();
  BLD_NORMAL(index, 5) = stshAllocStub();
  BLD_NORMAL(index, 6) = stshAllocStub();
  BLD_NORMAL(index, 7) = stshAllocStub();
  BLD_NORMAL(index, 8) = stshAllocStub();
  BLD_NORMAL(index, 9) = stshAllocStub();
}


/* 6ffe:01c5 */

/* Stubs for the building graphics of the three rows from `index`: ten normal cells (see
   stshTR_S_stubify0) and the nine ruin cells. */
void stshStubifyBld(int index)
{
  stshTR_S_stubify0(index);
  BLD_RUIN(index, 0) = stshAllocStub();
  BLD_RUIN(index, 1) = stshAllocStub();
  BLD_RUIN(index, 2) = stshAllocStub();
  BLD_RUIN(index, 3) = stshAllocStub();
  BLD_RUIN(index, 4) = stshAllocStub();
  BLD_RUIN(index, 5) = stshAllocStub();
  BLD_RUIN(index, 6) = stshAllocStub();
  BLD_RUIN(index, 7) = stshAllocStub();
  BLD_RUIN(index, 8) = stshAllocStub();
}


/* 6ffe:02f7 */

/* Set up the stash: allocate the record table, then either read it from STRONG.DAT or (with
   `updateFile`) rebuild STRONG.DAT from the LBM files, and give every image its record. */
void init_assets(char updateFile)
{
  int i;
  int x;
  int y;
  stg_tmp_t far *lbm;
  int row;                      /* the building row being filled */
  int blk;

  animInitSeqs();
  FAR_T_AS(cte_t, StshCtPtr) = stshAlloc(STSH_TABLE_SIZE);
  STSH_NEXT = FAR_T_AS(cte_t, StshCtPtr);
  StshCount = 0;
  allocSprSeqs();
  initStshTables();
  _fsetmem(BldGfxNormal, 0xba0, 0);
  _fsetmem(BldGfxRuin, 0xba0, 0);
  _fsetmem(BldFlags, 0x2e8, 0);
  STSH_CT_OFS = 0;
  if (updateFile) {
    StshFile = creat_wait_unlock_and_disk("strong.dat");
  } else {
    /* the file starts with the offset of the record table */
    StshFile = open_wait_unlock_and_disk("strong.dat");
    read(StshFile, &StshCtOfs, 4);
    lseek(StshFile, STSH_CT_OFS, SEEK_SET);
    stshReadFile(StshFile, (char far *)STSH_TABLE, STSH_TABLE_SIZE);
    close(StshFile);
  }
  if (updateFile) {
    write(StshFile, &StshFileSizeVar, 4);
    STSH_CT_OFS += 4;
  }
  if (updateFile) {
    lbm = grabLbm(0x81, 0, 0);
    MOUSE_CURSORS[0] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 0, 0xa, 0xf));
    MOUSE_CURSORS[1] = stshStoreFile(stshRleCut(PIXELS(lbm), 0x4d, 0xb, 0x5d, 0x1b));
    MOUSE_CURSORS[2] = stshStoreFile(stshRleCut(PIXELS(lbm), 0x60, 0x37, 0x6d, 0x3e));
    MOUSE_CURSORS[3] = stshStoreFile(stshRleCut(PIXELS(lbm), 0x9f, 0x16, 0xab, 0x20));
    stgFreeTmp(lbm);
  } else {
    MOUSE_CURSORS[0] = stshAllocStub();
    MOUSE_CURSORS[1] = stshAllocStub();
    MOUSE_CURSORS[2] = stshAllocStub();
    MOUSE_CURSORS[3] = stshAllocStub();
  }
  if (updateFile) {
    lbm = grabLbmTR(1);
  }
  i = 0;
  for (y = 1; y <= 0x2d; y += 0x2c) {
    for (x = 1; x <= 0x9d; x += 0x34) {
      if (updateFile) {
        BIGCOMP_GFX[i] = stshStoreFile(stshRleCut(PIXELS(lbm), x, y, x + 0x32, y + 0x2a));
        i++;
      } else {
        BIGCOMP_GFX[i] = stshAllocStub();
        i++;
      }
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbm(0x1fc, 0, 0);
  }
  for (i = 0; i < 0xc; i++) {
    if (updateFile) {
      TIME_OF_DAY_GFX[i] = stshStoreFile(stshRleCut(PIXELS(lbm), i * 0x17 + 6, 0x15, i * 0x17 + 0x1b, 0x3e));
    } else {
      TIME_OF_DAY_GFX[i] = stshAllocStub();
    }
  }
  for (i = 0; i < 6; i++) {
    if (updateFile) {
      ANIM_FRAMES[i] = stshStoreFile(stshRleCut(PIXELS(lbm), i * 0x17 + 9, 0x48, i * 0x17 + 0x16, 0x4b));
    } else {
      ANIM_FRAMES[i] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(0x50);
    BLD_NORMAL(1, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x28, 0xad, 0x32, 0xb3));
    BLD_NORMAL(2, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x8c, 0x6c, 0x96, 0x72));
    BLD_NORMAL(3, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0xf0, 0x2b, 0xfc, 0x31));
    BLD_RUIN(1, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x28, 0x6c, 0x32, 0x72));
    BLD_RUIN(2, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x8c, 0xad, 0x96, 0xb3));
    BLD_RUIN(3, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0xf0, 0x6c, 0xfc, 0x72));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(1, 1) = stshAllocStub();
    BLD_NORMAL(2, 1) = stshAllocStub();
    BLD_NORMAL(3, 1) = stshAllocStub();
    BLD_RUIN(1, 1) = stshAllocStub();
    BLD_RUIN(2, 1) = stshAllocStub();
    BLD_RUIN(3, 1) = stshAllocStub();
  }
  row = 4;
  if (updateFile) {
    lbm = grabLbmTR(0x183);
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 0x82, 0x61, 0xc2, 0xb, -5));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x82, 0xc7, 0xc2, 0xb, -5));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xcc, 0x82, 0x124, 0xc2, 0xb, -5));
    BLD_NORMAL(row + 1, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 0x41, 0x61, 0x81, 0xb, -5));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x41, 0xc7, 0x81, 0xb, -5));
    BLD_NORMAL(row + 1, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xcc, 0x41, 0x124, 0x81, 0xb, -5));
    BLD_NORMAL(row + 2, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 0, 0x61, 0x40, 0xb, -5));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0, 0xbf, 0x40, 0xb, -5));
    BLD_NORMAL(row + 2, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xcc, 0, 0x124, 0x40, 0xb, -5));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1e5);
    BLD_RUIN(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 0x82, 0x61, 0xc2, 0xb, -5));
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x82, 0xc7, 0xc2, 0xb, -5));
    BLD_RUIN(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xcc, 0x82, 0x124, 0xc2, 0xb, -5));
    BLD_RUIN(row + 1, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 0x41, 0x61, 0x81, 0xb, -5));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x41, 0xc7, 0x81, 0xb, -5));
    BLD_RUIN(row + 1, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xcc, 0x41, 0x124, 0x81, 0xb, -5));
    BLD_RUIN(row + 2, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 0, 0x61, 0x40, 0xb, -5));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0, 0xbf, 0x40, 0xb, -5));
    BLD_RUIN(row + 2, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xcc, 0, 0x124, 0x40, 0xb, -5));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = 7;
  if (updateFile) {
    lbm = grabLbmTR(0x188);
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0x82, 0x63, 0xc2, 0x1a, -1));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x82, 0xc7, 0xc2, 0x1a, -1));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xc8, 0x82, 0x12b, 0xc2, 0x1a, -1));
    BLD_NORMAL(row + 1, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0x41, 0x63, 0x81, 0x1a, -1));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x41, 0xc7, 0x81, 0x1a, -1));
    BLD_NORMAL(row + 1, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xc8, 0x41, 0x12b, 0x81, 0x1a, -1));
    BLD_NORMAL(row + 2, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0, 0x63, 0x40, 0x1a, 7));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0, 0xc7, 0x40, 0x1a, 7));
    BLD_NORMAL(row + 2, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xc8, 0, 0x12b, 0x40, 0x1a, 7));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x189);
    BLD_RUIN(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0x82, 0x63, 0xc2, 0x1a, -1));
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x82, 0xc7, 0xc2, 0x1a, -1));
    BLD_RUIN(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xc8, 0x82, 0x12b, 0xc2, 0x1a, -1));
    BLD_RUIN(row + 1, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0x41, 0x63, 0x81, 0x1a, -1));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x41, 0xc7, 0x81, 0x1a, -1));
    BLD_RUIN(row + 1, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xc8, 0x41, 0x12b, 0x81, 0x1a, -1));
    BLD_RUIN(row + 2, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0, 0x63, 0x40, 0x1a, 7));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0, 0xc7, 0x40, 0x1a, 7));
    BLD_RUIN(row + 2, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xc8, 0, 0x12b, 0x40, 0x1a, 7));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = 0xa;
  if (updateFile) {
    lbm = grabLbmTR(0x38);
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 0x97, 0x5b, 0xb4, 0, -0x19));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 0x97, 0xb9, 0xb4, 0, -0x19));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 0x97, 0x12b, 0xb4, 0, -0x19));
    BLD_NORMAL(row + 1, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 0x48, 0x5b, 0x73, 0, -0xb));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 0x48, 0xb9, 0x73, 0, -0xb));
    BLD_NORMAL(row + 1, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 0x48, 0x12b, 0x73, 0, -0xb));
    BLD_NORMAL(row + 2, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 6, 0x5b, 0x3b, 0, -1));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 6, 0xb9, 0x3b, 0, -1));
    BLD_NORMAL(row + 2, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 6, 0x12b, 0x3b, 0, -1));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1bc);
    BLD_RUIN(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 0x97, 0x5b, 0xb4, 0, -0x19));
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 0x97, 0xb9, 0xb4, 0, -0x19));
    BLD_RUIN(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 0x97, 0x12b, 0xb4, 0, -0x19));
    BLD_RUIN(row + 1, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 0x48, 0x5b, 0x73, 0, -0xb));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 0x48, 0xb9, 0x73, 0, -0xb));
    BLD_RUIN(row + 1, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 0x48, 0x12b, 0x73, 0, -0xb));
    BLD_RUIN(row + 2, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 6, 0x5b, 0x3b, 0, -1));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 6, 0xb9, 0x3b, 0, -1));
    BLD_RUIN(row + 2, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 6, 0x12b, 0x3b, 0, -1));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = 0xd;
  if (updateFile) {
    lbm = grabLbmTR(0x1bf);
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x82, 0x59, 0xb4, 0, -3));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x82, 0xbf, 0xb4, 0, -3));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd4, 0x82, 0x12a, 0xb4, 0, -3));
    BLD_NORMAL(row + 1, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x41, 0x59, 0x73, 0, -3));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x41, 0xbf, 0x73, 0, -3));
    BLD_NORMAL(row + 1, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd4, 0x41, 0x12a, 0x73, 0, -3));
    BLD_NORMAL(row + 2, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 9, 0x59, 0x3b, 0, -3));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 9, 0xbf, 0x3b, 0, -3));
    BLD_NORMAL(row + 2, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd4, 9, 0x12a, 0x3b, 0, -3));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1c0);
    BLD_RUIN(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x82, 0x59, 0xb4, 0, -3));
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x82, 0xbf, 0xb4, 0, -3));
    BLD_RUIN(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd4, 0x82, 0x12a, 0xb4, 0, -3));
    BLD_RUIN(row + 1, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x41, 0x59, 0x73, 0, -3));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x41, 0xbf, 0x73, 0, -3));
    BLD_RUIN(row + 1, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd4, 0x41, 0x12a, 0x73, 0, -3));
    BLD_RUIN(row + 2, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 9, 0x59, 0x3b, 0, -3));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 9, 0xbf, 0x3b, 0, -3));
    BLD_RUIN(row + 2, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd4, 9, 0x12a, 0x3b, 0, -3));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = 0x10;
  if (updateFile) {
    grabBldLbm(0x73, 0x74, row);
  } else {
    stshStubifyBld(row);
  }
  row = 0x13;
  if (updateFile) {
    grabBldLbm(0x1a7, 0x1be, row);
    row += 3;
    grabBldLbm(0x138, 0x139, row);
    row += 3;
  } else {
    stshStubifyBld(row);
    row += 3;
    stshStubifyBld(row);
    row += 3;
  }
  row = 0x19;
  if (updateFile) {
    lbm = grabLbmTR(0x1cb);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 0x44, 0x5c, 0xb6, -4, 0x38));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x44, 0xbf, 0xb6, -3, 0x38));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd0, 0x44, 0x123, 0xb6, -1, 0x38));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1cc);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 0x44, 0x5c, 0xb6, -4, 0x38));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x44, 0xbf, 0xb6, -3, 0x38));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd0, 0x44, 0x123, 0xb6, -1, 0x38));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row + 1, 1) = stshAllocStub();
    BLD_NORMAL(row + 2, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
    BLD_RUIN(row + 1, 1) = stshAllocStub();
    BLD_RUIN(row + 2, 1) = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  row = 0x1c;
  if (updateFile) {
    lbm = grabLbmTR(0xac);
  }
  for (i = 0; i < 3; i++) {
    if (updateFile) {
      BLD_NORMAL(row + i, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), i * 0x64 + 0x14, 0x21, i * 0x64 + 0x63, 0x74, 8, 0x1c));
    } else {
      BLD_NORMAL(row + i, 1) = stshAllocStub();
    }
    BLD_NORMAL(row + i, 0) = BLD_NORMAL(row + i, 1);
    BLD_NORMAL(row + i, 2) = BLD_NORMAL(row + i, 1);
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(0xaf);
  }
  for (i = 0; i < 3; i++) {
    if (updateFile) {
      BLD_RUIN(row + i, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), i * 0x64 + 0x14, 0x21, i * 0x64 + 0x63, 0x74, 8, 0x1c));
    } else {
      BLD_RUIN(row + i, 1) = stshAllocStub();
    }
    BLD_RUIN(row + i, 0) = BLD_RUIN(row + i, 1);
    BLD_RUIN(row + i, 2) = BLD_RUIN(row + i, 1);
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  row = 0x1f;
  if (updateFile) {
    lbm = grabLbmTR(0xae);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x82, 0xc7, 0xc2, 0x1a, -4));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x41, 0xc7, 0x81, 0x1a, -4));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0, 0xc7, 0x40, 0x1a, -4));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0xb0);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x82, 0xc7, 0xc2, 0x1a, -4));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x41, 0xc7, 0x81, 0x1a, -4));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0, 0xc7, 0x40, 0x1a, -4));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row + 1, 1) = stshAllocStub();
    BLD_NORMAL(row + 2, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
    BLD_RUIN(row + 1, 1) = stshAllocStub();
    BLD_RUIN(row + 2, 1) = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  row = 0x22;
  if (updateFile) {
    grabBldLbm(0x1c1, 0x1c2, row);
  } else {
    stshStubifyBld(row);
  }
  row = 0x25;
  if (updateFile) {
    grabBldLbm(0x186, 0x187, row);
  } else {
    stshStubifyBld(row);
  }
  row = 0x28;
  if (updateFile) {
    grabBldLbm(0x185, 0x1ba, row);
  } else {
    stshStubifyBld(row);
  }
  row = 0x2b;
  if (updateFile) {
    lbm = grabLbmTR(0x18a);
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 0x97, 0x5b, 0xb4, -0xa, -0x1a));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 0x97, 0xb9, 0xb4, -0xa, -0x1a));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 0x97, 0x12b, 0xb4, -0xa, -0x1a));
    BLD_NORMAL(row + 1, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 0x48, 0x5b, 0x73, -0xa, -0xc));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 0x48, 0xb9, 0x73, -0xa, -0xc));
    BLD_NORMAL(row + 1, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 0x48, 0x12b, 0x73, -0xa, -0xc));
    BLD_NORMAL(row + 2, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 6, 0x5b, 0x3b, -0xa, -4));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 6, 0xb9, 0x3b, -0xa, -4));
    BLD_NORMAL(row + 2, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 6, 0x12b, 0x3b, -0xa, -4));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1bb);
    BLD_RUIN(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 0x97, 0x5b, 0xb4, -0xa, -0x1a));
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 0x97, 0xb9, 0xb4, -0xa, -0x1a));
    BLD_RUIN(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 0x97, 0x12b, 0xb4, -0xa, -0x1a));
    BLD_RUIN(row + 1, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 0x48, 0x5b, 0x73, -0xa, -0xc));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 0x48, 0xb9, 0x73, -0xa, -0xc));
    BLD_RUIN(row + 1, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 0x48, 0x12b, 0x73, -0xa, -0xc));
    BLD_RUIN(row + 2, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 6, 0x5b, 0x3b, -0xa, -4));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 6, 0xb9, 0x3b, -0xa, -4));
    BLD_RUIN(row + 2, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd8, 6, 0x12b, 0x3b, -0xa, -4));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = 0x2e;
  if (updateFile) {
    lbm = grabLbmTR(0xad);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0x82, 0x63, 0xc2, 0x1a, 0));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x82, 0xc7, 0xc2, 0x1a, 0));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xc8, 0x82, 0x12b, 0xc2, 0x1a, 0));
    BLD_NORMAL(row + 3, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0x41, 0x63, 0x81, 0x1a, 0));
    BLD_NORMAL(row + 4, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x64, 0x41, 0xc7, 0x81, 0x1a, 0));
    BLD_NORMAL(row + 5, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xc8, 0x41, 0x12b, 0x81, 0x1a, 0));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row + 1, 1) = stshAllocStub();
    BLD_NORMAL(row + 2, 1) = stshAllocStub();
    BLD_NORMAL(row + 3, 1) = stshAllocStub();
    BLD_NORMAL(row + 4, 1) = stshAllocStub();
    BLD_NORMAL(row + 5, 1) = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  bldGfxSpread3Rows(row + 3);
  row = 0x34;
  if (updateFile) {
    grabBldLbm(0x13a, 0x13b, row);
    grabBldLbm(0x13c, 0x13d, row + 3);
  } else {
    stshStubifyBld(row);
    stshStubifyBld(row + 3);
  }
  row = 0x3a;
  if (updateFile) {
    lbm = grabLbmTR(0x140);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x3a, 0x8d, 0x86, 0xc7, -4, 0));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x3a, 0x54, 0x86, 0x8e, -4, 0));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x3a, 0x19, 0x86, 0x53, -4, 0));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x141);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x3a, 0x8d, 0x86, 0xc7, -4, 0));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x3a, 0x54, 0x86, 0x8e, -4, 0));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x3a, 0x19, 0x86, 0x53, -4, 0));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row + 1, 1) = stshAllocStub();
    BLD_NORMAL(row + 2, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
    BLD_RUIN(row + 1, 1) = stshAllocStub();
    BLD_RUIN(row + 2, 1) = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  row = 0x3d;
  if (updateFile) {
    lbm = grabLbmTR(0x1f4);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL(0x3d + blk * 6, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0, blk * 0x30 + 0x32, 0x36, 0, 1));
      BLD_NORMAL(0x3d + blk * 6, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
      BLD_NORMAL(0x3d + blk * 6, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
    } else {
      BLD_NORMAL(0x3d + blk * 6, 0) = stshAllocStub();
      BLD_NORMAL(0x3d + blk * 6, 1) = stshAllocStub();
      BLD_NORMAL(0x3d + blk * 6, 2) = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(0x1f5);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL(0x3e + blk * 6, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0, blk * 0x30 + 0x32, 0x36, 0, 1));
      BLD_NORMAL(0x3e + blk * 6, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
      BLD_NORMAL(0x3e + blk * 6, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
    } else {
      BLD_NORMAL(0x3e + blk * 6, 0) = stshAllocStub();
      BLD_NORMAL(0x3e + blk * 6, 1) = stshAllocStub();
      BLD_NORMAL(0x3e + blk * 6, 2) = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(0x1f6);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL(0x3f + blk * 6, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0, blk * 0x30 + 0x32, 0x36, 0, 1));
      BLD_NORMAL(0x3f + blk * 6, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
      BLD_NORMAL(0x3f + blk * 6, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
    } else {
      BLD_NORMAL(0x3f + blk * 6, 0) = stshAllocStub();
      BLD_NORMAL(0x3f + blk * 6, 1) = stshAllocStub();
      BLD_NORMAL(0x3f + blk * 6, 2) = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(0x1f7);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL(0x40 + blk * 6, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0, blk * 0x30 + 0x32, 0x36, 0, 1));
      BLD_NORMAL(0x40 + blk * 6, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
      BLD_NORMAL(0x40 + blk * 6, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
    } else {
      BLD_NORMAL(0x40 + blk * 6, 0) = stshAllocStub();
      BLD_NORMAL(0x40 + blk * 6, 1) = stshAllocStub();
      BLD_NORMAL(0x40 + blk * 6, 2) = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(0x1f8);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL(0x41 + blk * 6, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0, blk * 0x30 + 0x32, 0x36, 0, 1));
      BLD_NORMAL(0x41 + blk * 6, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
      BLD_NORMAL(0x41 + blk * 6, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
    } else {
      BLD_NORMAL(0x41 + blk * 6, 0) = stshAllocStub();
      BLD_NORMAL(0x41 + blk * 6, 1) = stshAllocStub();
      BLD_NORMAL(0x41 + blk * 6, 2) = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(0x1f9);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL(0x42 + blk * 6, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0, blk * 0x30 + 0x32, 0x36, 0, 1));
      BLD_NORMAL(0x42 + blk * 6, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
      BLD_NORMAL(0x42 + blk * 6, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 0x30 + 3, 0x3e, blk * 0x30 + 0x32, 0x74, 0, 1));
    } else {
      BLD_NORMAL(0x42 + blk * 6, 0) = stshAllocStub();
      BLD_NORMAL(0x42 + blk * 6, 1) = stshAllocStub();
      BLD_NORMAL(0x42 + blk * 6, 2) = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  for (i = 0; i < 0x12; i++) {
    bldGfxCopyRow(i + 0x43, i + 0x55);
  }
  if (updateFile) {
    lbm = grabLbmTR(0xb);
  }
  for (blk = 0; blk < 3; blk++) {
    for (i = 0; i < 3; i++) {
      if (updateFile) {
        BLD_NORMAL(blk * 3 + i + 0x67, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), i * 0x64, blk * 0x41, i * 0x64 + 0x63, blk * 0x41 + 0x40, 0x1e, -4));
      } else {
        BLD_NORMAL(blk * 3 + i + 0x67, 0) = stshAllocStub();
      }
      BLD_NORMAL(blk * 3 + i + 0x67, 1) = BLD_NORMAL(blk * 3 + i + 0x67, 0);
      BLD_NORMAL(blk * 3 + i + 0x67, 2) = BLD_NORMAL(blk * 3 + i + 0x67, 0);
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x34);
  }
  if (updateFile) {
    BLD_NORMAL(0x70, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xa7, 0xc, 0xce, 0x20, -4, -0x25));
  } else {
    BLD_NORMAL(0x70, 1) = stshAllocStub();
  }
  bldGfxSpreadRow(0x70);
  if (updateFile) {
    BLD_NORMAL(0x71, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xa7, 0x2d, 0xce, 0x41, -4, -0x25));
  } else {
    BLD_NORMAL(0x71, 1) = stshAllocStub();
  }
  bldGfxSpreadRow(0x71);
  if (updateFile) {
    BLD_NORMAL(0x72, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xa7, 0x4e, 0xce, 0x62, -4, -0x25));
  } else {
    BLD_NORMAL(0x72, 1) = stshAllocStub();
  }
  bldGfxSpreadRow(0x72);
  if (updateFile) {
    for (i = 0; i < 6; i++) {
      ANIM_SEQ(1)[i] = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd, i * 0x21 + 0x14, 0x10, i * 0x21 + 0x20, -0x16, -0x2c));
      ANIM_SEQ(2)[i] = stshStoreFile(stshRleType2(PIXELS(lbm), 0x5f, i * 0x21 + 0x14, 0x62, i * 0x21 + 0x20, -0x16, -0x2c));
    }
    ANIM_SEQ(1)[6] = stshStoreFile(stshRleType2(PIXELS(lbm), 0x2b, 0x14, 0x2e, 0x20, -0x16, -0x2c));
    ANIM_SEQ(2)[6] = stshStoreFile(stshRleType2(PIXELS(lbm), 0x7d, 0x14, 0x80, 0x20, -0x16, -0x2c));
    stgFreeTmp(lbm);
  } else {
    for (i = 0; i < 6; i++) {
      ANIM_SEQ(1)[i] = stshAllocStub();
      ANIM_SEQ(2)[i] = stshAllocStub();
    }
    ANIM_SEQ(1)[6] = stshAllocStub();
    ANIM_SEQ(2)[6] = stshAllocStub();
  }
  BLD_FLAGS(0x71, 0) = 2;
  BLD_FLAGS(0x71, 1) = 2;
  BLD_FLAGS(0x71, 2) = 2;
  BLD_FLAGS(0x72, 0) = 3;
  BLD_FLAGS(0x72, 1) = 3;
  BLD_FLAGS(0x72, 2) = 3;
  row = 0x73;
  if (updateFile) {
    lbm = grabLbmTR(0x134);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x56, 0x55, 0xb4, -2, 0x26));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x56, 0xbf, 0xb4, -2, 0x26));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd0, 0x56, 0x12a, 0xb4, 0, 0x26));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x135);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x56, 0x55, 0xb4, -2, 0x26));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x56, 0xbf, 0xb4, -2, 0x26));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd0, 0x56, 0x12a, 0xb4, 0, 0x26));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row + 1, 1) = stshAllocStub();
    BLD_NORMAL(row + 2, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
    BLD_RUIN(row + 1, 1) = stshAllocStub();
    BLD_RUIN(row + 2, 1) = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  row = 0x76;
  if (updateFile) {
    lbm = grabLbmTR(0x1d3);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 4, 0x4a, 0x5b, 0xb4, -3, 0x32));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 0x4a, 0xc3, 0xb4, -3, 0x32));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xcc, 0x4a, 0x12b, 0xb4, 3, 0x32));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1d4);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 4, 0x4a, 0x5b, 0xb4, -3, 0x32));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6e, 0x4a, 0xc3, 0xb4, -3, 0x32));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xcc, 0x4a, 0x12b, 0xb4, 3, 0x32));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row + 1, 1) = stshAllocStub();
    BLD_NORMAL(row + 2, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
    BLD_RUIN(row + 1, 1) = stshAllocStub();
    BLD_RUIN(row + 2, 1) = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  bldGfxCopy3Rows(0x76, 0x79);
  bldGfxCopy3Rows(0x73, 0x7c);
  bldGfxCopy3Rows(0x76, 0x7f);
  row = 0x82;
  if (updateFile) {
    lbm = grabLbmTR(0x201);
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x46, 0x56, 0xb4, 0, 0x34));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd7, 0x46, 0x12a, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x202);
    BLD_RUIN(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x46, 0x56, 0xb4, 0, 0x34));
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    BLD_RUIN(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd7, 0x46, 0x12a, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 0) = stshAllocStub();
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row, 2) = stshAllocStub();
    BLD_RUIN(row, 0) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
    BLD_RUIN(row, 2) = stshAllocStub();
  }
  row = 0x83;
  if (updateFile) {
    lbm = grabLbmTR(0x205);
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x46, 0x56, 0xb4, 0, 0x34));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd7, 0x46, 0x12a, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x206);
    BLD_RUIN(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x46, 0x56, 0xb4, 0, 0x34));
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    BLD_RUIN(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd7, 0x46, 0x12a, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 0) = stshAllocStub();
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row, 2) = stshAllocStub();
    BLD_RUIN(row, 0) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
    BLD_RUIN(row, 2) = stshAllocStub();
  }
  row = 0x84;
  if (updateFile) {
    lbm = grabLbmTR(0x20d);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x20e);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
  }
  BLD_NORMAL(row, 0) = BLD_NORMAL(row, 1);
  BLD_NORMAL(row, 2) = BLD_NORMAL(row, 1);
  BLD_RUIN(row, 0) = BLD_RUIN(row, 1);
  BLD_RUIN(row, 2) = BLD_RUIN(row, 1);
  row = 0x85;
  if (updateFile) {
    lbm = grabLbmTR(0x203);
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x46, 0x56, 0xb4, 0, 0x34));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd7, 0x46, 0x12a, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x204);
    BLD_RUIN(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 0x46, 0x56, 0xb4, 0, 0x34));
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    BLD_RUIN(row, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd7, 0x46, 0x12a, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 0) = stshAllocStub();
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row, 2) = stshAllocStub();
    BLD_RUIN(row, 0) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
    BLD_RUIN(row, 2) = stshAllocStub();
  }
  row = 0x86;
  if (updateFile) {
    lbm = grabLbmTR(0x207);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x208);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
  }
  BLD_NORMAL(row, 0) = BLD_NORMAL(row, 1);
  BLD_NORMAL(row, 2) = BLD_NORMAL(row, 1);
  BLD_RUIN(row, 0) = BLD_RUIN(row, 1);
  BLD_RUIN(row, 2) = BLD_RUIN(row, 1);
  row = 0x87;
  if (updateFile) {
    lbm = grabLbmTR(0x209);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x20a);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0xb4, 0, 0x34));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
  }
  BLD_NORMAL(row, 0) = BLD_NORMAL(row, 1);
  BLD_NORMAL(row, 2) = BLD_NORMAL(row, 1);
  BLD_RUIN(row, 0) = BLD_RUIN(row, 1);
  BLD_RUIN(row, 2) = BLD_RUIN(row, 1);
  row = 0x88;
  if (updateFile) {
    lbm = grabLbmTR(0x20b);
    for (i = 0; i < 5; i++) {
      ANIM_SEQ(0)[i] = stshStoreFile(stshRleType2(PIXELS(lbm), i * 0x22 + 0x50, 0x27, i * 0x22 + 0x68, 0x3a, -0x44, 0x16));
    }
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x52, 0x57, 0xde, 0xb5, 0x16, 0x20));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x20c);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x52, 0x57, 0xde, 0xb5, 0x16, 0x20));
    stgFreeTmp(lbm);
  } else {
    for (i = 0; i < 5; i++) {
      ANIM_SEQ(0)[i] = stshAllocStub();
    }
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
  }
  bldGfxSpreadRow(row);
  BLD_FLAGS(row, 0) = 1;
  BLD_FLAGS(row, 1) = 1;
  BLD_FLAGS(row, 2) = 1;
  row++;
  if (updateFile) {
    lbm = grabLbmTR(0x9c);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0x65, 0x13f, 0xc7, 0x3c, 0x1a));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0, 0x13f, 0x64, 0x3c, 0x1c));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1b9);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0x65, 0x13f, 0xc7, 0x3c, 0x1a));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0, 0x13f, 0x64, 0x3c, 0x1c));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x9d);
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0x46, 0x13f, 0xc1, 0x3c, 0x33));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1b8);
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0x46, 0x13f, 0xc1, 0x3c, 0x33));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row + 1, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
    BLD_RUIN(row + 1, 1) = stshAllocStub();
    BLD_NORMAL(row + 2, 1) = stshAllocStub();
    BLD_RUIN(row + 2, 1) = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  bldGfxCopy3Rows(0x73, 0x8c);
  row = 0x8f;
  if (updateFile) {
    lbm = grabLbmTR(0x13e);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 8, 0x32, 0x6e, 0x9a, -4, 0x2d));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6f, 0x32, 0xd4, 0x9a, -4, 0x2d));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd5, 0x32, 0x139, 0x9a, -4, 0x2d));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x13f);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 8, 0x32, 0x6e, 0x9a, -4, 0x2d));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x6f, 0x32, 0xd4, 0x9a, -4, 0x2d));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd5, 0x32, 0x139, 0x9a, -4, 0x2d));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row + 1, 1) = stshAllocStub();
    BLD_NORMAL(row + 2, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
    BLD_RUIN(row + 1, 1) = stshAllocStub();
    BLD_RUIN(row + 2, 1) = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  row = 0x92;
  if (updateFile) {
    lbm = grabLbm(0x11, 0, 0);
    grabRemap(lbm->aptr, 0xff, 0);
  }
  /* a 2x3 sheet of 135x65 cells, the top-left one empty */
  for (blk = 0; blk < 3; blk++) {
    for (i = 0; i < 2; i++) {
      if (i != 0 || blk != 0) {
        if (updateFile) {
          BLD_NORMAL(row, 0) = stshStoreFile(stshRleType2(PIXELS(lbm), i * 0x87, blk * 0x41, i * 0x87 + 0x86, blk * 0x41 + 0x40, 0x1e, -0xa));
        } else {
          BLD_NORMAL(row, 0) = stshAllocStub();
        }
        BLD_NORMAL(row, 1) = BLD_NORMAL(row, 0);
        BLD_NORMAL(row, 2) = BLD_NORMAL(row, 0);
        row++;
      }
    }
  }
  row = 0x97;
  if (updateFile) {
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1f);
  }
  if (updateFile) {
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 0x12, 0xc8, 0x21));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x83, 0x4a, 0xb3, 0x82));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x1f, 0x31, 0x4f, 0x37));
  } else {
    BLD_NORMAL(row, 0) = stshAllocStub();
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row, 2) = stshAllocStub();
  }
  BLD_NORMAL(row + 1, 0) = BLD_NORMAL(row, 0);
  BLD_NORMAL(row + 1, 1) = BLD_NORMAL(row, 1);
  BLD_NORMAL(row + 1, 2) = BLD_NORMAL(row, 2);
  BLD_NORMAL(row + 2, 0) = BLD_NORMAL(row, 0);
  BLD_NORMAL(row + 2, 1) = BLD_NORMAL(row, 1);
  BLD_NORMAL(row + 2, 2) = BLD_NORMAL(row, 2);
  row += 3;
  if (updateFile) {
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 0x31, 0xc8, 0x41));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x1f, 0x4a, 0x4f, 0x82));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x83, 0x31, 0xb3, 0x37));
  } else {
    BLD_NORMAL(row, 0) = stshAllocStub();
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row, 2) = stshAllocStub();
  }
  BLD_NORMAL(row + 1, 0) = BLD_NORMAL(row, 0);
  BLD_NORMAL(row + 1, 1) = BLD_NORMAL(row, 1);
  BLD_NORMAL(row + 1, 2) = BLD_NORMAL(row, 2);
  BLD_NORMAL(row + 2, 0) = BLD_NORMAL(row, 0);
  BLD_NORMAL(row + 2, 1) = BLD_NORMAL(row, 1);
  BLD_NORMAL(row + 2, 2) = BLD_NORMAL(row, 2);
  row += 3;
  if (updateFile) {
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 1, 0xc8, 0x11));
  } else {
    BLD_NORMAL(row, 0) = stshAllocStub();
  }
  BLD_NORMAL(row, 1) = BLD_NORMAL(row - 2, 1);
  if (updateFile) {
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleCut(PIXELS(lbm), 0xe7, 0x31, 0x117, 0x37));
  } else {
    BLD_NORMAL(row, 2) = stshAllocStub();
  }
  BLD_NORMAL(row + 1, 0) = BLD_NORMAL(row, 0);
  BLD_NORMAL(row + 1, 1) = BLD_NORMAL(row, 1);
  BLD_NORMAL(row + 1, 2) = BLD_NORMAL(row, 2);
  BLD_NORMAL(row + 2, 0) = BLD_NORMAL(row, 0);
  BLD_NORMAL(row + 2, 1) = BLD_NORMAL(row, 1);
  BLD_NORMAL(row + 2, 2) = BLD_NORMAL(row, 2);
  row += 3;
  row = 0xa0;
  if (updateFile) {
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x33);
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x83, 0x31, 0xdb, 0x41));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x83, 0x4a, 0xb3, 0x82));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x83, 0x3b, 0xb3, 0x41));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 0) = stshAllocStub();
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row, 2) = stshAllocStub();
  }
  row++;
  BLD_NORMAL(row, 0) = BLD_NORMAL(row - 1, 0);
  BLD_NORMAL(row, 1) = BLD_NORMAL(row - 1, 1);
  BLD_NORMAL(row, 2) = BLD_NORMAL(row - 1, 2);
  row = 0xa2;
  if (updateFile) {
    lbm = grabLbmTR(0x120);
    BLD_NORMAL(row, 0) = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 0x33, 0xc8, 0x41));
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x1f, 0x4a, 0x4f, 0x82));
    BLD_NORMAL(row, 2) = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 0x33, 0x30, 0x39));
    BLD_NORMAL(row + 2, 0) = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 0xe, 0xc8, 0x1c));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0x83, 0x4a, 0xb3, 0x82));
    BLD_NORMAL(row + 2, 2) = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 0xe, 0x30, 0x14));
    BLD_NORMAL(row + 4, 0) = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 0xa8, 0xc8, 0xc3));
    BLD_NORMAL(row + 4, 1) = stshStoreFile(stshRleCut(PIXELS(lbm), 0xe7, 0x4a, 0x117, 0x82));
    BLD_NORMAL(row + 4, 2) = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0xa8, 0x30, 0xbb, 0, 0xd));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 0) = stshAllocStub();
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row, 2) = stshAllocStub();
    BLD_NORMAL(row + 2, 0) = stshAllocStub();
    BLD_NORMAL(row + 2, 1) = stshAllocStub();
    BLD_NORMAL(row + 2, 2) = stshAllocStub();
    BLD_NORMAL(row + 4, 0) = stshAllocStub();
    BLD_NORMAL(row + 4, 1) = stshAllocStub();
    BLD_NORMAL(row + 4, 2) = stshAllocStub();
  }
  BLD_NORMAL(row + 1, 0) = BLD_NORMAL(row, 0);
  BLD_NORMAL(row + 1, 1) = BLD_NORMAL(row, 1);
  BLD_NORMAL(row + 1, 2) = BLD_NORMAL(row, 2);
  BLD_NORMAL(row + 3, 0) = BLD_NORMAL(row + 2, 0);
  BLD_NORMAL(row + 3, 1) = BLD_NORMAL(row + 2, 1);
  BLD_NORMAL(row + 3, 2) = BLD_NORMAL(row + 2, 2);
  BLD_NORMAL(row + 5, 0) = BLD_NORMAL(row + 3, 0);
  BLD_NORMAL(row + 5, 1) = BLD_NORMAL(row + 3, 1);
  BLD_NORMAL(row + 5, 2) = BLD_NORMAL(row + 3, 2);
  row += 6;
  if (updateFile) {
    lbm = grabLbmTR(0x1ce);
    BLD_NORMAL(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd, 0x1c, 0x60, 0x77, 0, 0x20));
    BLD_NORMAL(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x77, 0x1c, 0xca, 0x77, 0, 0x20));
    BLD_NORMAL(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xe2, 0x1c, 0x135, 0x77, 0, 0x20));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1cf);
    BLD_RUIN(row, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xd, 0x1c, 0x60, 0x77, 0, 0x20));
    BLD_RUIN(row + 1, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0x77, 0x1c, 0xca, 0x77, 0, 0x20));
    BLD_RUIN(row + 2, 1) = stshStoreFile(stshRleType2(PIXELS(lbm), 0xe2, 0x1c, 0x135, 0x77, 0, 0x20));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL(row, 1) = stshAllocStub();
    BLD_NORMAL(row + 1, 1) = stshAllocStub();
    BLD_NORMAL(row + 2, 1) = stshAllocStub();
    BLD_RUIN(row, 1) = stshAllocStub();
    BLD_RUIN(row + 1, 1) = stshAllocStub();
    BLD_RUIN(row + 2, 1) = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  init_assets1(updateFile);
  init_assets2(updateFile);
  if (updateFile) {
    stshWriteFile(StshFile, (char far *)STSH_TABLE, (long)StshCount * sizeof(cte_t));
    lseek(StshFile, 0L, SEEK_SET);
    write(StshFile, &StshCtOfs, 4);
    close(StshFile);
  }
  if (updateFile && StshCount != STSH_MAX_RECORDS) {
    printf("getcache %d  SIZESTASH %d  \r", StshCount, STSH_MAX_RECORDS);
    biosReadKey();
  }
  stshInitPtrs();
}


/* 6ffe:733c */

/* Link all the records of the table into the LRU list in table order: StshCacheTail is the
   first record, StshCacheHead the last. */
void stshInitPtrs(void)
{
  cte_t far *rec;
  int i;

  StshCacheTail = STSH_TABLE;
  STSH_TABLE->next = 0;
  STSH_TABLE->prev = mkp(STSH_TABLE + 1);
  for (i = 1; i < StshCount - 1; i++) {
    rec = mkp(STSH_TABLE + i);
    rec->prev = mkp(STSH_TABLE + i + 1);
    rec->next = mkp(STSH_TABLE + i - 1);
  }
  StshCacheHead = mkp(STSH_TABLE + StshCount - 1);
  StshCacheHead->prev = 0;
  StshCacheHead->next = mkp(STSH_TABLE + StshCount - 2);
}
