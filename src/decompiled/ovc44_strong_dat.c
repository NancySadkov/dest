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
   of the ruined building, and three flags, stored row after row. */
#define BLD_NORMAL          ((void far * (far *)[3])BldGfxNormal)
#define BLD_RUIN            ((void far * (far *)[3])BldGfxRuin)
#define BLD_FLAGS           ((unsigned char (far *)[3])BldFlags)

/* The other image tables filled here. */
#define MOUSE_CURSORS       ((void far * far *)MiceCursors)
#define BIGCOMP_GFX         ((void far * far *)LbmBigcomp50x42)    /* the 8 big compass frames */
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
  BLD_NORMAL[index][0] = stshAllocStub();
  BLD_NORMAL[index][1] = stshAllocStub();
  BLD_NORMAL[index][2] = stshAllocStub();
  BLD_NORMAL[index][3] = stshAllocStub();
  BLD_NORMAL[index][4] = stshAllocStub();
  BLD_NORMAL[index][5] = stshAllocStub();
  BLD_NORMAL[index][6] = stshAllocStub();
  BLD_NORMAL[index][7] = stshAllocStub();
  BLD_NORMAL[index][8] = stshAllocStub();
  BLD_NORMAL[index][9] = stshAllocStub();
}


/* 6ffe:01c5 */

/* Stubs for the building graphics of the three rows from `index`: ten normal cells (see
   stshTR_S_stubify0) and the nine ruin cells. */
void stshStubifyBld(int index)
{
  stshTR_S_stubify0(index);
  BLD_RUIN[index][0] = stshAllocStub();
  BLD_RUIN[index][1] = stshAllocStub();
  BLD_RUIN[index][2] = stshAllocStub();
  BLD_RUIN[index][3] = stshAllocStub();
  BLD_RUIN[index][4] = stshAllocStub();
  BLD_RUIN[index][5] = stshAllocStub();
  BLD_RUIN[index][6] = stshAllocStub();
  BLD_RUIN[index][7] = stshAllocStub();
  BLD_RUIN[index][8] = stshAllocStub();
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
  unsigned row;                 /* the building row being filled (unsigned: the image scales
                                   row + n as a whole instead of folding n into the offset) */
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
    lbm = grabLbm(129, 0, 0);
    MOUSE_CURSORS[0] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 0, 10, 15));
    MOUSE_CURSORS[1] = stshStoreFile(stshRleCut(PIXELS(lbm), 77, 11, 93, 27));
    MOUSE_CURSORS[2] = stshStoreFile(stshRleCut(PIXELS(lbm), 96, 55, 109, 62));
    MOUSE_CURSORS[3] = stshStoreFile(stshRleCut(PIXELS(lbm), 159, 22, 171, 32));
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
  for (y = 1; y <= 45; y += 44) {
    for (x = 1; x <= 157; x += 52) {
      if (updateFile) {
        BIGCOMP_GFX[i] = stshStoreFile(stshRleCut(PIXELS(lbm), x, y, x + 50, y + 42));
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
    lbm = grabLbm(508, 0, 0);
  }
  for (i = 0; i < 12; i++) {
    if (updateFile) {
      TIME_OF_DAY_GFX[i] = stshStoreFile(stshRleCut(PIXELS(lbm), i * 23 + 6, 21, i * 23 + 27, 62));
    } else {
      TIME_OF_DAY_GFX[i] = stshAllocStub();
    }
  }
  for (i = 0; i < 6; i++) {
    if (updateFile) {
      blitFrame[i] = stshStoreFile(stshRleCut(PIXELS(lbm), i * 23 + 9, 72, i * 23 + 22, 75));
    } else {
      blitFrame[i] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(80);
    BLD_NORMAL[1][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 40, 173, 50, 179));
    BLD_NORMAL[2][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 140, 108, 150, 114));
    BLD_NORMAL[3][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 240, 43, 252, 49));
    BLD_RUIN[1][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 40, 108, 50, 114));
    BLD_RUIN[2][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 140, 173, 150, 179));
    BLD_RUIN[3][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 240, 108, 252, 114));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[1][1] = stshAllocStub();
    BLD_NORMAL[2][1] = stshAllocStub();
    BLD_NORMAL[3][1] = stshAllocStub();
    BLD_RUIN[1][1] = stshAllocStub();
    BLD_RUIN[2][1] = stshAllocStub();
    BLD_RUIN[3][1] = stshAllocStub();
  }
  row = 4;
  if (updateFile) {
    lbm = grabLbmTR(387);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 130, 97, 194, 11, -5));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 130, 199, 194, 11, -5));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 204, 130, 292, 194, 11, -5));
    BLD_NORMAL[row + 1][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 65, 97, 129, 11, -5));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 65, 199, 129, 11, -5));
    BLD_NORMAL[row + 1][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 204, 65, 292, 129, 11, -5));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 0, 97, 64, 11, -5));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 0, 191, 64, 11, -5));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 204, 0, 292, 64, 11, -5));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(485);
    BLD_RUIN[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 130, 97, 194, 11, -5));
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 130, 199, 194, 11, -5));
    BLD_RUIN[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 204, 130, 292, 194, 11, -5));
    BLD_RUIN[row + 1][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 65, 97, 129, 11, -5));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 65, 199, 129, 11, -5));
    BLD_RUIN[row + 1][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 204, 65, 292, 129, 11, -5));
    BLD_RUIN[row + 2][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 0, 97, 64, 11, -5));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 0, 191, 64, 11, -5));
    BLD_RUIN[row + 2][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 204, 0, 292, 64, 11, -5));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = 7;
  if (updateFile) {
    lbm = grabLbmTR(392);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 130, 99, 194, 26, -1));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 130, 199, 194, 26, -1));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 200, 130, 299, 194, 26, -1));
    BLD_NORMAL[row + 1][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 65, 99, 129, 26, -1));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 65, 199, 129, 26, -1));
    BLD_NORMAL[row + 1][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 200, 65, 299, 129, 26, -1));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0, 99, 64, 26, 7));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 0, 199, 64, 26, 7));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 200, 0, 299, 64, 26, 7));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(393);
    BLD_RUIN[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 130, 99, 194, 26, -1));
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 130, 199, 194, 26, -1));
    BLD_RUIN[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 200, 130, 299, 194, 26, -1));
    BLD_RUIN[row + 1][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 65, 99, 129, 26, -1));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 65, 199, 129, 26, -1));
    BLD_RUIN[row + 1][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 200, 65, 299, 129, 26, -1));
    BLD_RUIN[row + 2][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0, 99, 64, 26, 7));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 0, 199, 64, 26, 7));
    BLD_RUIN[row + 2][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 200, 0, 299, 64, 26, 7));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = 10;
  if (updateFile) {
    lbm = grabLbmTR(56);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 151, 91, 180, 0, -25));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 151, 185, 180, 0, -25));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 151, 299, 180, 0, -25));
    BLD_NORMAL[row + 1][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 72, 91, 115, 0, -11));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 72, 185, 115, 0, -11));
    BLD_NORMAL[row + 1][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 72, 299, 115, 0, -11));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 6, 91, 59, 0, -1));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 6, 185, 59, 0, -1));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 6, 299, 59, 0, -1));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(444);
    BLD_RUIN[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 151, 91, 180, 0, -25));
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 151, 185, 180, 0, -25));
    BLD_RUIN[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 151, 299, 180, 0, -25));
    BLD_RUIN[row + 1][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 72, 91, 115, 0, -11));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 72, 185, 115, 0, -11));
    BLD_RUIN[row + 1][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 72, 299, 115, 0, -11));
    BLD_RUIN[row + 2][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 6, 91, 59, 0, -1));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 6, 185, 59, 0, -1));
    BLD_RUIN[row + 2][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 6, 299, 59, 0, -1));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = 13;
  if (updateFile) {
    lbm = grabLbmTR(447);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 130, 89, 180, 0, -3));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 130, 191, 180, 0, -3));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 212, 130, 298, 180, 0, -3));
    BLD_NORMAL[row + 1][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 65, 89, 115, 0, -3));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 65, 191, 115, 0, -3));
    BLD_NORMAL[row + 1][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 212, 65, 298, 115, 0, -3));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 9, 89, 59, 0, -3));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 9, 191, 59, 0, -3));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 212, 9, 298, 59, 0, -3));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(448);
    BLD_RUIN[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 130, 89, 180, 0, -3));
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 130, 191, 180, 0, -3));
    BLD_RUIN[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 212, 130, 298, 180, 0, -3));
    BLD_RUIN[row + 1][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 65, 89, 115, 0, -3));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 65, 191, 115, 0, -3));
    BLD_RUIN[row + 1][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 212, 65, 298, 115, 0, -3));
    BLD_RUIN[row + 2][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 9, 89, 59, 0, -3));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 9, 191, 59, 0, -3));
    BLD_RUIN[row + 2][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 212, 9, 298, 59, 0, -3));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = 16;
  if (updateFile) {
    grabBldLbm(115, 116, row);
  } else {
    stshStubifyBld(row);
  }
  row = 19;
  if (updateFile) {
    grabBldLbm(423, 446, row);
    row += 3;
    grabBldLbm(312, 313, row);
    row += 3;
  } else {
    stshStubifyBld(row);
    row += 3;
    stshStubifyBld(row);
    row += 3;
  }
  row = 25;
  if (updateFile) {
    lbm = grabLbmTR(459);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 68, 92, 182, -4, 56));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 68, 191, 182, -3, 56));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 208, 68, 291, 182, -1, 56));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(460);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 9, 68, 92, 182, -4, 56));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 68, 191, 182, -3, 56));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 208, 68, 291, 182, -1, 56));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row + 1][1] = stshAllocStub();
    BLD_NORMAL[row + 2][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row + 1][1] = stshAllocStub();
    BLD_RUIN[row + 2][1] = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  row = 28;
  if (updateFile) {
    lbm = grabLbmTR(172);
  }
  for (i = 0; i < 3; i++) {
    if (updateFile) {
      BLD_NORMAL[row + i][1] = stshStoreFile(stshRleType2(PIXELS(lbm), i * 100 + 20, 33,
                                                          i * 100 + 99, 116, 8, 28));
    } else {
      BLD_NORMAL[row + i][1] = stshAllocStub();
    }
    BLD_NORMAL[row + i][0] = BLD_NORMAL[row + i][1];
    BLD_NORMAL[row + i][2] = BLD_NORMAL[row + i][1];
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(175);
  }
  for (i = 0; i < 3; i++) {
    if (updateFile) {
      BLD_RUIN[row + i][1] = stshStoreFile(stshRleType2(PIXELS(lbm), i * 100 + 20, 33,
                                                        i * 100 + 99, 116, 8, 28));
    } else {
      BLD_RUIN[row + i][1] = stshAllocStub();
    }
    BLD_RUIN[row + i][0] = BLD_RUIN[row + i][1];
    BLD_RUIN[row + i][2] = BLD_RUIN[row + i][1];
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  row = 31;
  if (updateFile) {
    lbm = grabLbmTR(174);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 130, 199, 194, 26, -4));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 65, 199, 129, 26, -4));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 0, 199, 64, 26, -4));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(176);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 130, 199, 194, 26, -4));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 65, 199, 129, 26, -4));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 0, 199, 64, 26, -4));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row + 1][1] = stshAllocStub();
    BLD_NORMAL[row + 2][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row + 1][1] = stshAllocStub();
    BLD_RUIN[row + 2][1] = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  row = 34;
  if (updateFile) {
    grabBldLbm(449, 450, row);
  } else {
    stshStubifyBld(row);
  }
  row = 37;
  if (updateFile) {
    grabBldLbm(390, 391, row);
  } else {
    stshStubifyBld(row);
  }
  row = 40;
  if (updateFile) {
    grabBldLbm(389, 442, row);
  } else {
    stshStubifyBld(row);
  }
  row = 43;
  if (updateFile) {
    lbm = grabLbmTR(394);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 151, 91, 180, -10, -26));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 151, 185, 180, -10, -26));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 151, 299, 180, -10, -26));
    BLD_NORMAL[row + 1][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 72, 91, 115, -10, -12));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 72, 185, 115, -10, -12));
    BLD_NORMAL[row + 1][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 72, 299, 115, -10, -12));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 6, 91, 59, -10, -4));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 6, 185, 59, -10, -4));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 6, 299, 59, -10, -4));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(443);
    BLD_RUIN[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 151, 91, 180, -10, -26));
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 151, 185, 180, -10, -26));
    BLD_RUIN[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 151, 299, 180, -10, -26));
    BLD_RUIN[row + 1][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 72, 91, 115, -10, -12));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 72, 185, 115, -10, -12));
    BLD_RUIN[row + 1][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 72, 299, 115, -10, -12));
    BLD_RUIN[row + 2][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 6, 6, 91, 59, -10, -4));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 6, 185, 59, -10, -4));
    BLD_RUIN[row + 2][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 216, 6, 299, 59, -10, -4));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = 46;
  if (updateFile) {
    lbm = grabLbmTR(173);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 130, 99, 194, 26, 0));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 130, 199, 194, 26, 0));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 200, 130, 299, 194, 26, 0));
    BLD_NORMAL[row + 3][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 65, 99, 129, 26, 0));
    BLD_NORMAL[row + 4][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 100, 65, 199, 129, 26, 0));
    BLD_NORMAL[row + 5][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 200, 65, 299, 129, 26, 0));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row + 1][1] = stshAllocStub();
    BLD_NORMAL[row + 2][1] = stshAllocStub();
    BLD_NORMAL[row + 3][1] = stshAllocStub();
    BLD_NORMAL[row + 4][1] = stshAllocStub();
    BLD_NORMAL[row + 5][1] = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  bldGfxSpread3Rows(row + 3);
  row = 52;
  if (updateFile) {
    grabBldLbm(314, 315, row);
    grabBldLbm(316, 317, row + 3);
  } else {
    stshStubifyBld(row);
    stshStubifyBld(row + 3);
  }
  row = 58;
  if (updateFile) {
    lbm = grabLbmTR(320);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 58, 141, 134, 199, -4, 0));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 58, 84, 134, 142, -4, 0));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 58, 25, 134, 83, -4, 0));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(321);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 58, 141, 134, 199, -4, 0));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 58, 84, 134, 142, -4, 0));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 58, 25, 134, 83, -4, 0));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row + 1][1] = stshAllocStub();
    BLD_NORMAL[row + 2][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row + 1][1] = stshAllocStub();
    BLD_RUIN[row + 2][1] = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  row = 61;
  if (updateFile) {
    lbm = grabLbmTR(500);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[61 + blk * 6][0] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[61 + blk * 6][1] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[61 + blk * 6][2] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[61 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[61 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[61 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(501);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[62 + blk * 6][0] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[62 + blk * 6][1] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[62 + blk * 6][2] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[62 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[62 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[62 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(502);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[63 + blk * 6][0] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[63 + blk * 6][1] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[63 + blk * 6][2] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[63 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[63 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[63 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(503);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[64 + blk * 6][0] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[64 + blk * 6][1] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[64 + blk * 6][2] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[64 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[64 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[64 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(504);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[65 + blk * 6][0] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[65 + blk * 6][1] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[65 + blk * 6][2] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[65 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[65 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[65 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(505);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[66 + blk * 6][0] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[66 + blk * 6][1] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[66 + blk * 6][2] = stshStoreFile(stshRleType2(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[66 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[66 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[66 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  for (i = 0; i < 18; i++) {
    bldGfxCopyRow(i + 67, i + 85);
  }
  if (updateFile) {
    lbm = grabLbmTR(11);
  }
  for (blk = 0; blk < 3; blk++) {
    for (i = 0; i < 3; i++) {
      if (updateFile) {
        BLD_NORMAL[blk * 3 + i + 103][0] =
            stshStoreFile(stshRleType2(PIXELS(lbm), i * 100, blk * 65, i * 100 + 99,
                                       blk * 65 + 64, 30, -4));
      } else {
        BLD_NORMAL[blk * 3 + i + 103][0] = stshAllocStub();
      }
      BLD_NORMAL[blk * 3 + i + 103][1] = BLD_NORMAL[blk * 3 + i + 103][0];
      BLD_NORMAL[blk * 3 + i + 103][2] = BLD_NORMAL[blk * 3 + i + 103][0];
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
    lbm = grabLbmTR(52);
  }
  if (updateFile) {
    BLD_NORMAL[112][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 167, 12, 206, 32, -4, -37));
  } else {
    BLD_NORMAL[112][1] = stshAllocStub();
  }
  bldGfxSpreadRow(112);
  if (updateFile) {
    BLD_NORMAL[113][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 167, 45, 206, 65, -4, -37));
  } else {
    BLD_NORMAL[113][1] = stshAllocStub();
  }
  bldGfxSpreadRow(113);
  if (updateFile) {
    BLD_NORMAL[114][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 167, 78, 206, 98, -4, -37));
  } else {
    BLD_NORMAL[114][1] = stshAllocStub();
  }
  bldGfxSpreadRow(114);
  if (updateFile) {
    for (i = 0; i < 6; i++) {
      ANIM_SEQ(1)[i] = stshStoreFile(stshRleType2(PIXELS(lbm), 13, i * 33 + 20, 16, i * 33 + 32,
                                                  -22, -44));
      ANIM_SEQ(2)[i] = stshStoreFile(stshRleType2(PIXELS(lbm), 95, i * 33 + 20, 98, i * 33 + 32,
                                                  -22, -44));
    }
    ANIM_SEQ(1)[6] = stshStoreFile(stshRleType2(PIXELS(lbm), 43, 20, 46, 32, -22, -44));
    ANIM_SEQ(2)[6] = stshStoreFile(stshRleType2(PIXELS(lbm), 125, 20, 128, 32, -22, -44));
    stgFreeTmp(lbm);
  } else {
    for (i = 0; i < 6; i++) {
      ANIM_SEQ(1)[i] = stshAllocStub();
      ANIM_SEQ(2)[i] = stshAllocStub();
    }
    ANIM_SEQ(1)[6] = stshAllocStub();
    ANIM_SEQ(2)[6] = stshAllocStub();
  }
  BLD_FLAGS[113][0] = 2;
  BLD_FLAGS[113][1] = 2;
  BLD_FLAGS[113][2] = 2;
  BLD_FLAGS[114][0] = 3;
  BLD_FLAGS[114][1] = 3;
  BLD_FLAGS[114][2] = 3;
  row = 115;
  if (updateFile) {
    lbm = grabLbmTR(308);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 86, 85, 180, -2, 38));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 86, 191, 180, -2, 38));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 208, 86, 298, 180, 0, 38));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(309);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 86, 85, 180, -2, 38));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 86, 191, 180, -2, 38));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 208, 86, 298, 180, 0, 38));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row + 1][1] = stshAllocStub();
    BLD_NORMAL[row + 2][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row + 1][1] = stshAllocStub();
    BLD_RUIN[row + 2][1] = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  row = 118;
  if (updateFile) {
    lbm = grabLbmTR(467);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 4, 74, 91, 180, -3, 50));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 74, 195, 180, -3, 50));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 204, 74, 299, 180, 3, 50));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(468);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 4, 74, 91, 180, -3, 50));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 110, 74, 195, 180, -3, 50));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 204, 74, 299, 180, 3, 50));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row + 1][1] = stshAllocStub();
    BLD_NORMAL[row + 2][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row + 1][1] = stshAllocStub();
    BLD_RUIN[row + 2][1] = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  bldGfxCopy3Rows(118, 121);
  bldGfxCopy3Rows(115, 124);
  bldGfxCopy3Rows(118, 127);
  row = 130;
  if (updateFile) {
    lbm = grabLbmTR(513);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(514);
    BLD_RUIN[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_RUIN[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][0] = stshAllocStub();
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row][2] = stshAllocStub();
    BLD_RUIN[row][0] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row][2] = stshAllocStub();
  }
  row = 131;
  if (updateFile) {
    lbm = grabLbmTR(517);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(518);
    BLD_RUIN[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_RUIN[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][0] = stshAllocStub();
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row][2] = stshAllocStub();
    BLD_RUIN[row][0] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row][2] = stshAllocStub();
  }
  row = 132;
  if (updateFile) {
    lbm = grabLbmTR(525);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(526);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
  }
  BLD_NORMAL[row][0] = BLD_NORMAL[row][1];
  BLD_NORMAL[row][2] = BLD_NORMAL[row][1];
  BLD_RUIN[row][0] = BLD_RUIN[row][1];
  BLD_RUIN[row][2] = BLD_RUIN[row][1];
  row = 133;
  if (updateFile) {
    lbm = grabLbmTR(515);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(516);
    BLD_RUIN[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_RUIN[row][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][0] = stshAllocStub();
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row][2] = stshAllocStub();
    BLD_RUIN[row][0] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row][2] = stshAllocStub();
  }
  row = 134;
  if (updateFile) {
    lbm = grabLbmTR(519);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(520);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
  }
  BLD_NORMAL[row][0] = BLD_NORMAL[row][1];
  BLD_NORMAL[row][2] = BLD_NORMAL[row][1];
  BLD_RUIN[row][0] = BLD_RUIN[row][1];
  BLD_RUIN[row][2] = BLD_RUIN[row][1];
  row = 135;
  if (updateFile) {
    lbm = grabLbmTR(521);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(522);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
  }
  BLD_NORMAL[row][0] = BLD_NORMAL[row][1];
  BLD_NORMAL[row][2] = BLD_NORMAL[row][1];
  BLD_RUIN[row][0] = BLD_RUIN[row][1];
  BLD_RUIN[row][2] = BLD_RUIN[row][1];
  row = 136;
  if (updateFile) {
    lbm = grabLbmTR(523);
    for (i = 0; i < 5; i++) {
      ANIM_SEQ(0)[i] = stshStoreFile(stshRleType2(PIXELS(lbm), i * 34 + 80, 39, i * 34 + 104, 58,
                                                  -68, 22));
    }
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 82, 87, 222, 181, 22, 32));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(524);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 82, 87, 222, 181, 22, 32));
    stgFreeTmp(lbm);
  } else {
    for (i = 0; i < 5; i++) {
      ANIM_SEQ(0)[i] = stshAllocStub();
    }
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
  }
  bldGfxSpreadRow(row);
  BLD_FLAGS[row][0] = 1;
  BLD_FLAGS[row][1] = 1;
  BLD_FLAGS[row][2] = 1;
  row++;
  if (updateFile) {
    lbm = grabLbmTR(156);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 101, 319, 199, 60, 26));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0, 319, 100, 60, 28));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(441);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 101, 319, 199, 60, 26));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 0, 319, 100, 60, 28));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(157);
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 70, 319, 193, 60, 51));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(440);
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 70, 319, 193, 60, 51));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row + 1][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row + 1][1] = stshAllocStub();
    BLD_NORMAL[row + 2][1] = stshAllocStub();
    BLD_RUIN[row + 2][1] = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  bldGfxCopy3Rows(115, 140);
  row = 143;
  if (updateFile) {
    lbm = grabLbmTR(318);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 8, 50, 110, 154, -4, 45));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 111, 50, 212, 154, -4, 45));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 213, 50, 313, 154, -4, 45));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(319);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 8, 50, 110, 154, -4, 45));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 111, 50, 212, 154, -4, 45));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 213, 50, 313, 154, -4, 45));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row + 1][1] = stshAllocStub();
    BLD_NORMAL[row + 2][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row + 1][1] = stshAllocStub();
    BLD_RUIN[row + 2][1] = stshAllocStub();
  }
  bldGfxSpread3Rows(row);
  row = 146;
  if (updateFile) {
    lbm = grabLbm(17, 0, 0);
    grabRemap(lbm->aptr, 255, 0);
  }
  /* a 2x3 sheet of 135x65 cells, the top-left one empty */
  for (blk = 0; blk < 3; blk++) {
    for (i = 0; i < 2; i++) {
      if (i != 0 || blk != 0) {
        if (updateFile) {
          BLD_NORMAL[row][0] = stshStoreFile(stshRleType2(PIXELS(lbm), i * 135, blk * 65,
                                                          i * 135 + 134, blk * 65 + 64, 30, -10));
        } else {
          BLD_NORMAL[row][0] = stshAllocStub();
        }
        BLD_NORMAL[row][1] = BLD_NORMAL[row][0];
        BLD_NORMAL[row][2] = BLD_NORMAL[row][0];
        row++;
      }
    }
  }
  row = 151;
  if (updateFile) {
    stgFreeTmp(lbm);
    lbm = grabLbmTR(31);
  }
  if (updateFile) {
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 18, 200, 33));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 131, 74, 179, 130));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCut(PIXELS(lbm), 31, 49, 79, 55));
  } else {
    BLD_NORMAL[row][0] = stshAllocStub();
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row][2] = stshAllocStub();
  }
  BLD_NORMAL[row + 1][0] = BLD_NORMAL[row][0];
  BLD_NORMAL[row + 1][1] = BLD_NORMAL[row][1];
  BLD_NORMAL[row + 1][2] = BLD_NORMAL[row][2];
  BLD_NORMAL[row + 2][0] = BLD_NORMAL[row][0];
  BLD_NORMAL[row + 2][1] = BLD_NORMAL[row][1];
  BLD_NORMAL[row + 2][2] = BLD_NORMAL[row][2];
  row += 3;
  if (updateFile) {
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 49, 200, 65));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 31, 74, 79, 130));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCut(PIXELS(lbm), 131, 49, 179, 55));
  } else {
    BLD_NORMAL[row][0] = stshAllocStub();
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row][2] = stshAllocStub();
  }
  BLD_NORMAL[row + 1][0] = BLD_NORMAL[row][0];
  BLD_NORMAL[row + 1][1] = BLD_NORMAL[row][1];
  BLD_NORMAL[row + 1][2] = BLD_NORMAL[row][2];
  BLD_NORMAL[row + 2][0] = BLD_NORMAL[row][0];
  BLD_NORMAL[row + 2][1] = BLD_NORMAL[row][1];
  BLD_NORMAL[row + 2][2] = BLD_NORMAL[row][2];
  row += 3;
  if (updateFile) {
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 1, 200, 17));
  } else {
    BLD_NORMAL[row][0] = stshAllocStub();
  }
  BLD_NORMAL[row][1] = BLD_NORMAL[row - 2][1];
  if (updateFile) {
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCut(PIXELS(lbm), 231, 49, 279, 55));
  } else {
    BLD_NORMAL[row][2] = stshAllocStub();
  }
  BLD_NORMAL[row + 1][0] = BLD_NORMAL[row][0];
  BLD_NORMAL[row + 1][1] = BLD_NORMAL[row][1];
  BLD_NORMAL[row + 1][2] = BLD_NORMAL[row][2];
  BLD_NORMAL[row + 2][0] = BLD_NORMAL[row][0];
  BLD_NORMAL[row + 2][1] = BLD_NORMAL[row][1];
  BLD_NORMAL[row + 2][2] = BLD_NORMAL[row][2];
  row += 3;
  row = 160;
  if (updateFile) {
    stgFreeTmp(lbm);
    lbm = grabLbmTR(51);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCut(PIXELS(lbm), 131, 49, 219, 65));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 131, 74, 179, 130));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCut(PIXELS(lbm), 131, 59, 179, 65));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][0] = stshAllocStub();
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row][2] = stshAllocStub();
  }
  row++;
  BLD_NORMAL[row][0] = BLD_NORMAL[row - 1][0];
  BLD_NORMAL[row][1] = BLD_NORMAL[row - 1][1];
  BLD_NORMAL[row][2] = BLD_NORMAL[row - 1][2];
  row = 162;
  if (updateFile) {
    lbm = grabLbmTR(288);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 51, 200, 65));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 31, 74, 79, 130));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 51, 48, 57));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 14, 200, 28));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 131, 74, 179, 130));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 14, 48, 20));
    BLD_NORMAL[row + 4][0] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 168, 200, 195));
    BLD_NORMAL[row + 4][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 231, 74, 279, 130));
    BLD_NORMAL[row + 4][2] = stshStoreFile(stshRleType2(PIXELS(lbm), 0, 168, 48, 187, 0, 13));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][0] = stshAllocStub();
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row][2] = stshAllocStub();
    BLD_NORMAL[row + 2][0] = stshAllocStub();
    BLD_NORMAL[row + 2][1] = stshAllocStub();
    BLD_NORMAL[row + 2][2] = stshAllocStub();
    BLD_NORMAL[row + 4][0] = stshAllocStub();
    BLD_NORMAL[row + 4][1] = stshAllocStub();
    BLD_NORMAL[row + 4][2] = stshAllocStub();
  }
  BLD_NORMAL[row + 1][0] = BLD_NORMAL[row][0];
  BLD_NORMAL[row + 1][1] = BLD_NORMAL[row][1];
  BLD_NORMAL[row + 1][2] = BLD_NORMAL[row][2];
  BLD_NORMAL[row + 3][0] = BLD_NORMAL[row + 2][0];
  BLD_NORMAL[row + 3][1] = BLD_NORMAL[row + 2][1];
  BLD_NORMAL[row + 3][2] = BLD_NORMAL[row + 2][2];
  BLD_NORMAL[row + 5][0] = BLD_NORMAL[row + 3][0];
  BLD_NORMAL[row + 5][1] = BLD_NORMAL[row + 3][1];
  BLD_NORMAL[row + 5][2] = BLD_NORMAL[row + 3][2];
  row += 6;
  if (updateFile) {
    lbm = grabLbmTR(462);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 13, 28, 96, 119, 0, 32));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 119, 28, 202, 119, 0, 32));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 226, 28, 309, 119, 0, 32));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(463);
    BLD_RUIN[row][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 13, 28, 96, 119, 0, 32));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 119, 28, 202, 119, 0, 32));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleType2(PIXELS(lbm), 226, 28, 309, 119, 0, 32));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row + 1][1] = stshAllocStub();
    BLD_NORMAL[row + 2][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row + 1][1] = stshAllocStub();
    BLD_RUIN[row + 2][1] = stshAllocStub();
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
