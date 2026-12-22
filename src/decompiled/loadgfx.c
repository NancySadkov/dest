/*
 * loadgfx.c, overlay 44 - setting up the resource stash STRONG.DAT: the record table, the record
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
#define STSH_CT_OFS         (*(int32_t far *)&StshCtOfs)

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

/* Nine stubs for the building cells of the three rows from `index`: BLD_NORMAL[index][0..8]
   (the image addresses the three rows as one run of cells). */
void stshStubBuildingCells(int16_t index)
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
}


/* 6ffe:01c5 */

/* Stubs for the building graphics of the three rows from `index`: the nine normal cells (see
   stshStubBuildingCells) and the nine ruin cells. */
void stshStubifyBld(int16_t index)
{
  stshStubBuildingCells(index);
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
  int16_t i;
  int16_t x;
  int16_t y;
  stg_tmp_t far *lbm;
  uint16_t row;                 /* the building row being filled (unsigned: the image scales
                                   row + n as a whole instead of folding n into the offset) */
  int16_t blk;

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
    lbm = grabLbm(STASH_MOUSE03_LBM, 0, 0);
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
    lbm = grabLbmTR(STASH_BIGCOMP_LBM);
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
    lbm = grabLbm(STASH_HOURGLS4_LBM, 0, 0);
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
    lbm = grabLbmTR(STASH_FRMLND_LBM);
    BLD_NORMAL[BT_PLOT][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 40, 173, 50, 179));
    BLD_NORMAL[BT_FARM][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 140, 108, 150, 114));
    BLD_NORMAL[BT_PLANTATION][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 240, 43, 252, 49));
    BLD_RUIN[BT_PLOT][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 40, 108, 50, 114));
    BLD_RUIN[BT_FARM][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 140, 173, 150, 179));
    BLD_RUIN[BT_PLANTATION][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 240, 108, 252, 114));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[BT_PLOT][1] = stshAllocStub();
    BLD_NORMAL[BT_FARM][1] = stshAllocStub();
    BLD_NORMAL[BT_PLANTATION][1] = stshAllocStub();
    BLD_RUIN[BT_PLOT][1] = stshAllocStub();
    BLD_RUIN[BT_FARM][1] = stshAllocStub();
    BLD_RUIN[BT_PLANTATION][1] = stshAllocStub();
  }
  row = BT_GUEST_HOUSE;
  if (updateFile) {
    lbm = grabLbmTR(STASH_GENINN01_LBM);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 9, 130, 97, 194, 11, -5));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 130, 199, 194, 11, -5));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 204, 130, 292, 194, 11, -5));
    BLD_NORMAL[row + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 9, 65, 97, 129, 11, -5));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 65, 199, 129, 11, -5));
    BLD_NORMAL[row + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 204, 65, 292, 129, 11, -5));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 9, 0, 97, 64, 11, -5));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 0, 191, 64, 11, -5));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 204, 0, 292, 64, 11, -5));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_GENINN02_LBM);
    BLD_RUIN[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 9, 130, 97, 194, 11, -5));
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 130, 199, 194, 11, -5));
    BLD_RUIN[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 204, 130, 292, 194, 11, -5));
    BLD_RUIN[row + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 9, 65, 97, 129, 11, -5));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 65, 199, 129, 11, -5));
    BLD_RUIN[row + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 204, 65, 292, 129, 11, -5));
    BLD_RUIN[row + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 9, 0, 97, 64, 11, -5));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 0, 191, 64, 11, -5));
    BLD_RUIN[row + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 204, 0, 292, 64, 11, -5));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = BT_MAGICIANS_ROOM;
  if (updateFile) {
    lbm = grabLbmTR(STASH_MAGRES01_LBM);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 130, 99, 194, 26, -1));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 130, 199, 194, 26, -1));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 200, 130, 299, 194, 26, -1));
    BLD_NORMAL[row + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 65, 99, 129, 26, -1));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 65, 199, 129, 26, -1));
    BLD_NORMAL[row + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 200, 65, 299, 129, 26, -1));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 0, 99, 64, 26, 7));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 0, 199, 64, 26, 7));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 200, 0, 299, 64, 26, 7));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_MAGRES02_LBM);
    BLD_RUIN[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 130, 99, 194, 26, -1));
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 130, 199, 194, 26, -1));
    BLD_RUIN[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 200, 130, 299, 194, 26, -1));
    BLD_RUIN[row + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 65, 99, 129, 26, -1));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 65, 199, 129, 26, -1));
    BLD_RUIN[row + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 200, 65, 299, 129, 26, -1));
    BLD_RUIN[row + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 0, 99, 64, 26, 7));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 0, 199, 64, 26, 7));
    BLD_RUIN[row + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 200, 0, 299, 64, 26, 7));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = BT_SHRINE;
  if (updateFile) {
    lbm = grabLbmTR(STASH_CLETEM01_LBM);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 151, 91, 180, 0, -25));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 151, 185, 180, 0, -25));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 151, 299, 180, 0, -25));
    BLD_NORMAL[row + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 72, 91, 115, 0, -11));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 72, 185, 115, 0, -11));
    BLD_NORMAL[row + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 72, 299, 115, 0, -11));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 6, 91, 59, 0, -1));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 6, 185, 59, 0, -1));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 6, 299, 59, 0, -1));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_CLETEM02_LBM);
    BLD_RUIN[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 151, 91, 180, 0, -25));
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 151, 185, 180, 0, -25));
    BLD_RUIN[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 151, 299, 180, 0, -25));
    BLD_RUIN[row + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 72, 91, 115, 0, -11));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 72, 185, 115, 0, -11));
    BLD_RUIN[row + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 72, 299, 115, 0, -11));
    BLD_RUIN[row + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 6, 91, 59, 0, -1));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 6, 185, 59, 0, -1));
    BLD_RUIN[row + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 6, 299, 59, 0, -1));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = BT_THIEVES_DEN;
  if (updateFile) {
    lbm = grabLbmTR(STASH_THFGLD01_LBM);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 130, 89, 180, 0, -3));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 130, 191, 180, 0, -3));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 212, 130, 298, 180, 0, -3));
    BLD_NORMAL[row + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 65, 89, 115, 0, -3));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 65, 191, 115, 0, -3));
    BLD_NORMAL[row + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 212, 65, 298, 115, 0, -3));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 9, 89, 59, 0, -3));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 9, 191, 59, 0, -3));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 212, 9, 298, 59, 0, -3));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_THFGLD02_LBM);
    BLD_RUIN[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 130, 89, 180, 0, -3));
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 130, 191, 180, 0, -3));
    BLD_RUIN[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 212, 130, 298, 180, 0, -3));
    BLD_RUIN[row + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 65, 89, 115, 0, -3));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 65, 191, 115, 0, -3));
    BLD_RUIN[row + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 212, 65, 298, 115, 0, -3));
    BLD_RUIN[row + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 9, 89, 59, 0, -3));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 9, 191, 59, 0, -3));
    BLD_RUIN[row + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 212, 9, 298, 59, 0, -3));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = BT_GUARD_HOUSE_1;
  if (updateFile) {
    grabBldLbm(STASH_ARCH1_LBM, STASH_ARCH2_LBM, row);
  } else {
    stshStubifyBld(row);
  }
  row = BT_ELF_HOUSE;
  if (updateFile) {
    grabBldLbm(STASH_ELFRES01_LBM, STASH_ELFRES02_LBM, row);
    row += 3;
    grabBldLbm(STASH_FIGRES01_LBM, STASH_FIGRES02_LBM, row);
    row += 3;
  } else {
    stshStubifyBld(row);
    row += 3;
    stshStubifyBld(row);
    row += 3;
  }
  row = BT_MAGE_SCHOOL;
  if (updateFile) {
    lbm = grabLbmTR(STASH_MAGUNV01_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 9, 68, 92, 182, -4, 56));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 68, 191, 182, -3, 56));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 208, 68, 291, 182, -1, 56));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_MAGUNV02_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 9, 68, 92, 182, -4, 56));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 68, 191, 182, -3, 56));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 208, 68, 291, 182, -1, 56));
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
  row = BT_SMALL_TOWER_1;
  if (updateFile) {
    lbm = grabLbmTR(STASH_GENTOW01_LBM);
  }
  for (i = 0; i < 3; i++) {
    if (updateFile) {
      BLD_NORMAL[row + i][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), i * 100 + 20, 33,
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
    lbm = grabLbmTR(STASH_GENTOW02_LBM);
  }
  for (i = 0; i < 3; i++) {
    if (updateFile) {
      BLD_RUIN[row + i][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), i * 100 + 20, 33,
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
  row = BT_STORAGE_SHED;
  if (updateFile) {
    lbm = grabLbmTR(STASH_GENGRA01_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 130, 199, 194, 26, -4));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 65, 199, 129, 26, -4));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 0, 199, 64, 26, -4));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_GENGRA02_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 130, 199, 194, 26, -4));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 65, 199, 129, 26, -4));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 0, 199, 64, 26, -4));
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
  row = BT_THIEVES_HUT;
  if (updateFile) {
    grabBldLbm(STASH_THFRES01_LBM, STASH_THFRES02_LBM, row);
  } else {
    stshStubifyBld(row);
  }
  row = BT_CLERICS_CHAMBER;
  if (updateFile) {
    grabBldLbm(STASH_CLERES01_LBM, STASH_CLERES02_LBM, row);
  } else {
    stshStubifyBld(row);
  }
  row = BT_HALFLING_LODGE;
  if (updateFile) {
    grabBldLbm(STASH_HAFRES01_LBM, STASH_HAFRES02_LBM, row);
  } else {
    stshStubifyBld(row);
  }
  row = BT_GUARD_HOUSE_2;
  if (updateFile) {
    lbm = grabLbmTR(STASH_FIGHAL01_LBM);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 151, 91, 180, -10, -26));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 151, 185, 180, -10, -26));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 151, 299, 180, -10, -26));
    BLD_NORMAL[row + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 72, 91, 115, -10, -12));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 72, 185, 115, -10, -12));
    BLD_NORMAL[row + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 72, 299, 115, -10, -12));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 6, 91, 59, -10, -4));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 6, 185, 59, -10, -4));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 6, 299, 59, -10, -4));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_FIGHAL02_LBM);
    BLD_RUIN[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 151, 91, 180, -10, -26));
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 151, 185, 180, -10, -26));
    BLD_RUIN[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 151, 299, 180, -10, -26));
    BLD_RUIN[row + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 72, 91, 115, -10, -12));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 72, 185, 115, -10, -12));
    BLD_RUIN[row + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 72, 299, 115, -10, -12));
    BLD_RUIN[row + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 6, 6, 91, 59, -10, -4));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 6, 185, 59, -10, -4));
    BLD_RUIN[row + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 216, 6, 299, 59, -10, -4));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(row);
  }
  row = BT_MARKETPLACE_1;
  if (updateFile) {
    lbm = grabLbmTR(STASH_GENMKT01_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 130, 99, 194, 26, 0));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 130, 199, 194, 26, 0));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 200, 130, 299, 194, 26, 0));
    BLD_NORMAL[row + 3][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 65, 99, 129, 26, 0));
    BLD_NORMAL[row + 4][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 100, 65, 199, 129, 26, 0));
    BLD_NORMAL[row + 5][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 200, 65, 299, 129, 26, 0));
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
  row = BT_DWARVEN_HOME;
  if (updateFile) {
    grabBldLbm(STASH_DWFRES01_LBM, STASH_DWFRES02_LBM, row);
    grabBldLbm(STASH_DWFFRG01_LBM, STASH_DWFFRG02_LBM, row + 3);
  } else {
    stshStubifyBld(row);
    stshStubifyBld(row + 3);
  }
  row = BT_SOCIAL_CLUB;
  if (updateFile) {
    lbm = grabLbmTR(STASH_HAFHAL01_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 58, 141, 134, 199, -4, 0));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 58, 84, 134, 142, -4, 0));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 58, 25, 134, 83, -4, 0));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_HAFHAL02_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 58, 141, 134, 199, -4, 0));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 58, 84, 134, 142, -4, 0));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 58, 25, 134, 83, -4, 0));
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
  row = BT_TREE_1;
  if (updateFile) {
    lbm = grabLbmTR(STASH_TREE01_LBM);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[BT_TREE_1 + blk * 6][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[BT_TREE_1 + blk * 6][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[BT_TREE_1 + blk * 6][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[BT_TREE_1 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[BT_TREE_1 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[BT_TREE_1 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(STASH_TREE02_LBM);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[BT_TREE_2 + blk * 6][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[BT_TREE_2 + blk * 6][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[BT_TREE_2 + blk * 6][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[BT_TREE_2 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[BT_TREE_2 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[BT_TREE_2 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(STASH_TREE03_LBM);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[BT_TREE_3 + blk * 6][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[BT_TREE_3 + blk * 6][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[BT_TREE_3 + blk * 6][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[BT_TREE_3 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[BT_TREE_3 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[BT_TREE_3 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(STASH_TREE04_LBM);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[BT_TREE_4 + blk * 6][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[BT_TREE_4 + blk * 6][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[BT_TREE_4 + blk * 6][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[BT_TREE_4 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[BT_TREE_4 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[BT_TREE_4 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(STASH_TREE05_LBM);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[BT_TREE_5 + blk * 6][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[BT_TREE_5 + blk * 6][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[BT_TREE_5 + blk * 6][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[BT_TREE_5 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[BT_TREE_5 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[BT_TREE_5 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  if (updateFile) {
    lbm = grabLbmTR(STASH_TREE06_LBM);
  }
  for (blk = 0; blk < 4; blk++) {
    if (updateFile) {
      BLD_NORMAL[BT_TREE_6 + blk * 6][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 0,
                                                               blk * 48 + 50, 54, 0, 1));
      BLD_NORMAL[BT_TREE_6 + blk * 6][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
      BLD_NORMAL[BT_TREE_6 + blk * 6][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), blk * 48 + 3, 62,
                                                               blk * 48 + 50, 116, 0, 1));
    } else {
      BLD_NORMAL[BT_TREE_6 + blk * 6][0] = stshAllocStub();
      BLD_NORMAL[BT_TREE_6 + blk * 6][1] = stshAllocStub();
      BLD_NORMAL[BT_TREE_6 + blk * 6][2] = stshAllocStub();
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
  }
  for (i = 0; i < 18; i++) {
    bldGfxCopyRow(i + BT_TREE_7, i + BT_ELF_TREE_1);
  }
  if (updateFile) {
    lbm = grabLbmTR(STASH_ROCK01_LBM);
  }
  for (blk = 0; blk < 3; blk++) {
    for (i = 0; i < 3; i++) {
      if (updateFile) {
        BLD_NORMAL[blk * 3 + i + BT_ROCK_1][0] =
            stshStoreFile(stshRleCutHotspot(PIXELS(lbm), i * 100, blk * 65, i * 100 + 99,
                                       blk * 65 + 64, 30, -4));
      } else {
        BLD_NORMAL[blk * 3 + i + BT_ROCK_1][0] = stshAllocStub();
      }
      BLD_NORMAL[blk * 3 + i + BT_ROCK_1][1] = BLD_NORMAL[blk * 3 + i + BT_ROCK_1][0];
      BLD_NORMAL[blk * 3 + i + BT_ROCK_1][2] = BLD_NORMAL[blk * 3 + i + BT_ROCK_1][0];
    }
  }
  if (updateFile) {
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_MINE01_LBM);
  }
  if (updateFile) {
    BLD_NORMAL[BT_IRON_MINE][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 167, 12, 206, 32, -4, -37));
  } else {
    BLD_NORMAL[BT_IRON_MINE][1] = stshAllocStub();
  }
  bldGfxSpreadRow(BT_IRON_MINE);
  if (updateFile) {
    BLD_NORMAL[BT_GOLD_MINE][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 167, 45, 206, 65, -4, -37));
  } else {
    BLD_NORMAL[BT_GOLD_MINE][1] = stshAllocStub();
  }
  bldGfxSpreadRow(BT_GOLD_MINE);
  if (updateFile) {
    BLD_NORMAL[BT_GEM_MINE][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 167, 78, 206, 98, -4, -37));
  } else {
    BLD_NORMAL[BT_GEM_MINE][1] = stshAllocStub();
  }
  bldGfxSpreadRow(BT_GEM_MINE);
  if (updateFile) {
    for (i = 0; i < 6; i++) {
      ANIM_SEQ(1)[i] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 13, i * 33 + 20, 16, i * 33 + 32,
                                                  -22, -44));
      ANIM_SEQ(2)[i] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 95, i * 33 + 20, 98, i * 33 + 32,
                                                  -22, -44));
    }
    ANIM_SEQ(1)[6] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 43, 20, 46, 32, -22, -44));
    ANIM_SEQ(2)[6] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 125, 20, 128, 32, -22, -44));
    stgFreeTmp(lbm);
  } else {
    for (i = 0; i < 6; i++) {
      ANIM_SEQ(1)[i] = stshAllocStub();
      ANIM_SEQ(2)[i] = stshAllocStub();
    }
    ANIM_SEQ(1)[6] = stshAllocStub();
    ANIM_SEQ(2)[6] = stshAllocStub();
  }
  BLD_FLAGS[BT_GOLD_MINE][0] = 2;
  BLD_FLAGS[BT_GOLD_MINE][1] = 2;
  BLD_FLAGS[BT_GOLD_MINE][2] = 2;
  BLD_FLAGS[BT_GEM_MINE][0] = 3;
  BLD_FLAGS[BT_GEM_MINE][1] = 3;
  BLD_FLAGS[BT_GEM_MINE][2] = 3;
  row = BT_FIGHTER_KEEP;
  if (updateFile) {
    lbm = grabLbmTR(STASH_BUILD_FIGCAS01_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 86, 85, 180, -2, 38));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 86, 191, 180, -2, 38));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 208, 86, 298, 180, 0, 38));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_BUILD_FIGCAS02_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 86, 85, 180, -2, 38));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 86, 191, 180, -2, 38));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 208, 86, 298, 180, 0, 38));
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
  row = BT_THIEF_KEEP;
  if (updateFile) {
    lbm = grabLbmTR(STASH_MAGCAS01_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 4, 74, 91, 180, -3, 50));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 74, 195, 180, -3, 50));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 204, 74, 299, 180, 3, 50));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_MAGCAS02_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 4, 74, 91, 180, -3, 50));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 110, 74, 195, 180, -3, 50));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 204, 74, 299, 180, 3, 50));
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
  bldGfxCopy3Rows(BT_THIEF_KEEP, BT_MAGE_KEEP);
  bldGfxCopy3Rows(BT_FIGHTER_KEEP, BT_CLERIC_KEEP);
  bldGfxCopy3Rows(BT_THIEF_KEEP, BT_ELF_KEEP);
  row = BT_MINDARKS_KEEP;
  if (updateFile) {
    lbm = grabLbmTR(STASH_EVLCAS01_LBM);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_EVLCAS02_LBM);
    BLD_RUIN[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_RUIN[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][0] = stshAllocStub();
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row][2] = stshAllocStub();
    BLD_RUIN[row][0] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row][2] = stshAllocStub();
  }
  row = BT_KEEP_1;
  if (updateFile) {
    lbm = grabLbmTR(STASH_EVLCAS05_LBM);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_EVLCAS06_LBM);
    BLD_RUIN[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_RUIN[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][0] = stshAllocStub();
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row][2] = stshAllocStub();
    BLD_RUIN[row][0] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row][2] = stshAllocStub();
  }
  row = BT_KEEP_2;
  if (updateFile) {
    lbm = grabLbmTR(STASH_EVLCAS13_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_EVLCAS14_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
  }
  BLD_NORMAL[row][0] = BLD_NORMAL[row][1];
  BLD_NORMAL[row][2] = BLD_NORMAL[row][1];
  BLD_RUIN[row][0] = BLD_RUIN[row][1];
  BLD_RUIN[row][2] = BLD_RUIN[row][1];
  row = BT_KEEP_3;
  if (updateFile) {
    lbm = grabLbmTR(STASH_EVLCAS03_LBM);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_EVLCAS04_LBM);
    BLD_RUIN[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 70, 86, 180, 0, 52));
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    BLD_RUIN[row][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 215, 70, 298, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][0] = stshAllocStub();
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_NORMAL[row][2] = stshAllocStub();
    BLD_RUIN[row][0] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
    BLD_RUIN[row][2] = stshAllocStub();
  }
  row = BT_TOMB;
  if (updateFile) {
    lbm = grabLbmTR(STASH_EVLCAS07_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_EVLCAS08_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
  }
  BLD_NORMAL[row][0] = BLD_NORMAL[row][1];
  BLD_NORMAL[row][2] = BLD_NORMAL[row][1];
  BLD_RUIN[row][0] = BLD_RUIN[row][1];
  BLD_RUIN[row][2] = BLD_RUIN[row][1];
  row = BT_GIANT_MOUND;
  if (updateFile) {
    lbm = grabLbmTR(STASH_EVLCAS09_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_EVLCAS10_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 108, 70, 191, 180, 0, 52));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[row][1] = stshAllocStub();
    BLD_RUIN[row][1] = stshAllocStub();
  }
  BLD_NORMAL[row][0] = BLD_NORMAL[row][1];
  BLD_NORMAL[row][2] = BLD_NORMAL[row][1];
  BLD_RUIN[row][0] = BLD_RUIN[row][1];
  BLD_RUIN[row][2] = BLD_RUIN[row][1];
  row = BT_DRAGONS_LAIR;
  if (updateFile) {
    lbm = grabLbmTR(STASH_EVLCAS11_LBM);
    for (i = 0; i < 5; i++) {
      ANIM_SEQ(0)[i] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), i * 34 + 80, 39, i * 34 + 104, 58,
                                                  -68, 22));
    }
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 82, 87, 222, 181, 22, 32));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_EVLCAS12_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 82, 87, 222, 181, 22, 32));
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
    lbm = grabLbmTR(STASH_GENCAS01_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 101, 319, 199, 60, 26));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 0, 319, 100, 60, 28));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_GENCAS02_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 101, 319, 199, 60, 26));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 0, 319, 100, 60, 28));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_GENCAS03_LBM);
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 70, 319, 193, 60, 51));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_GENCAS04_LBM);
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 70, 319, 193, 60, 51));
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
  bldGfxCopy3Rows(BT_FIGHTER_KEEP, BT_DWARF_KEEP);
  row = BT_HALFLING_KEEP;
  if (updateFile) {
    lbm = grabLbmTR(STASH_HAFCAS01_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 8, 50, 110, 154, -4, 45));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 111, 50, 212, 154, -4, 45));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 213, 50, 313, 154, -4, 45));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_HAFCAS02_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 8, 50, 110, 154, -4, 45));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 111, 50, 212, 154, -4, 45));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 213, 50, 313, 154, -4, 45));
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
  row = BT_SWAMP_1;
  if (updateFile) {
    lbm = grabLbm(STASH_WATER1_LBM, 0, 0);
    grabRemap(lbm->aptr, 255, 0);
  }
  /* a 2x3 sheet of 135x65 cells, the top-left one empty */
  for (blk = 0; blk < 3; blk++) {
    for (i = 0; i < 2; i++) {
      if (i != 0 || blk != 0) {
        if (updateFile) {
          BLD_NORMAL[row][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), i * 135, blk * 65,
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
  row = BT_E_W_WALL;
  if (updateFile) {
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_WALL2_LBM);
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
  row = BT_E_W_BRIDGE;
  if (updateFile) {
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_BRIDGE_LBM);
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
  row = BT_E_W_GATE;
  if (updateFile) {
    lbm = grabLbmTR(STASH_GATE_LBM);
    BLD_NORMAL[row][0] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 51, 200, 65));
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 31, 74, 79, 130));
    BLD_NORMAL[row][2] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 51, 48, 57));
    BLD_NORMAL[row + 2][0] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 14, 200, 28));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 131, 74, 179, 130));
    BLD_NORMAL[row + 2][2] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 14, 48, 20));
    BLD_NORMAL[row + 4][0] = stshStoreFile(stshRleCut(PIXELS(lbm), 0, 168, 200, 195));
    BLD_NORMAL[row + 4][1] = stshStoreFile(stshRleCut(PIXELS(lbm), 231, 74, 279, 130));
    BLD_NORMAL[row + 4][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0, 168, 48, 187, 0, 13));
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
    lbm = grabLbmTR(STASH_ELFGAR01_LBM);
    BLD_NORMAL[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 13, 28, 96, 119, 0, 32));
    BLD_NORMAL[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 119, 28, 202, 119, 0, 32));
    BLD_NORMAL[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 226, 28, 309, 119, 0, 32));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_ELFGAR02_LBM);
    BLD_RUIN[row][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 13, 28, 96, 119, 0, 32));
    BLD_RUIN[row + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 119, 28, 202, 119, 0, 32));
    BLD_RUIN[row + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 226, 28, 309, 119, 0, 32));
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
  init_lateBuildingGfx(updateFile);
  init_remainingAssets(updateFile);
  if (updateFile) {
    stshWriteFile(StshFile, (char far *)STSH_TABLE, (int32_t)StshCount * sizeof(cte_t));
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
  int16_t i;

  StshCacheTail = STSH_TABLE;
  STSH_TABLE->next = 0;
  STSH_TABLE->prev = mkp(STSH_TABLE + 1);
  for (i = 1; i < (uint16_t)(StshCount - 1); i++) {
    rec = mkp(STSH_TABLE + i);
    rec->prev = mkp(STSH_TABLE + i + 1);
    rec->next = mkp(STSH_TABLE + i - 1);
  }
  StshCacheHead = mkp(STSH_TABLE + StshCount - 1);
  StshCacheHead->prev = 0;
  StshCacheHead->next = mkp(STSH_TABLE + StshCount - 2);
}
