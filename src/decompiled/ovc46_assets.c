/*
 * ovc46_assets.c - the building graphics of building types 0xab..0xd9.
 * original: 7a57:0000 - 7a57:3d0a (1 function)
 *
 * Every building type takes rows of three cuts (left, middle, right) in BldGfxNormal and
 * BldGfxRuin.  While the stash is built (`grab`) the cuts are RLE-encoded from the type's
 * normal and ruined LBM pictures and stored in the stash file; on a normal start the same
 * slots only get record stubs that the stash index fills in.  Some types reuse one cut for
 * all three columns or copy their first row into the rows that follow.
 */
#include "recovered.h"

/* The building graphics: per building type a row of three cuts (left, middle, right). */
#define BLD_NORMAL          ((void far * (far *)[3])BldGfxNormal)
#define BLD_RUIN            ((void far * (far *)[3])BldGfxRuin)

/* The pixels of a loaded LBM picture. */
#define PIXELS(lbm)         FAR_T_AS(unsigned char, (lbm)->aptr)


/* 7a57:0000 */

void init_lateBuildingGfx(char grab)
{
  uint16_t bt;                  /* the first building type (row) of the current block */
  stg_tmp_t far *lbm;

  bt = 0xab;
  if (grab) {
    lbm = grabLbmTR(0x1e9);
    BLD_NORMAL[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 0x7e, 0x6e, 0xb0, 0, -6));
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 0x7e, 0xc9, 0xb0, 0, -6));
    BLD_NORMAL[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 0x7e, 0x124, 0xb0, 0, -6));
    BLD_NORMAL[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 0x45, 0x6e, 0x77, 0, -6));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 0x45, 0xc9, 0x77, 0, -6));
    BLD_NORMAL[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 0x45, 0x124, 0x77, 0, -6));
    BLD_NORMAL[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 0xb, 0x6e, 0x3d, 0, -6));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 0xb, 0xc9, 0x3d, 0, -6));
    BLD_NORMAL[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 0xb, 0x124, 0x3d, 0, -6));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1ea);
    BLD_RUIN[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 0x7e, 0x6e, 0xb0, 0, -6));
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 0x7e, 0xc9, 0xb0, 0, -6));
    BLD_RUIN[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 0x7e, 0x124, 0xb0, 0, -6));
    BLD_RUIN[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 0x45, 0x6e, 0x77, 0, -6));
    BLD_RUIN[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 0x45, 0xc9, 0x77, 0, -6));
    BLD_RUIN[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 0x45, 0x124, 0x77, 0, -6));
    BLD_RUIN[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 0xb, 0x6e, 0x3d, 0, -6));
    BLD_RUIN[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 0xb, 0xc9, 0x3d, 0, -6));
    BLD_RUIN[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 0xb, 0x124, 0x3d, 0, -6));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(bt);
  }

  bt = 0xae;
  if (grab) {
    lbm = grabLbmTR(0x1eb);
    BLD_NORMAL[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x82, 0x5f, 0xb4, 0, -6));
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x82, 0xbf, 0xb4, 0, -6));
    BLD_NORMAL[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 0x82, 0x12a, 0xb4, 0, -6));
    BLD_NORMAL[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x46, 0x5f, 0x78, 0, -6));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0x78, 0, -6));
    BLD_NORMAL[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 0x46, 0x12a, 0x78, 0, -6));
    BLD_NORMAL[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 9, 0x5f, 0x3b, 0, -6));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 9, 0xbf, 0x3b, 0, -6));
    BLD_NORMAL[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 9, 0x12a, 0x3b, 0, -6));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1ec);
    BLD_RUIN[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x82, 0x5f, 0xb4, 0, -6));
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x82, 0xbf, 0xb4, 0, -6));
    BLD_RUIN[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 0x82, 0x12a, 0xb4, 0, -6));
    BLD_RUIN[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x46, 0x5f, 0x78, 0, -6));
    BLD_RUIN[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x46, 0xbf, 0x78, 0, -6));
    BLD_RUIN[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 0x46, 0x12a, 0x78, 0, -6));
    BLD_RUIN[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 9, 0x5f, 0x3b, 0, -6));
    BLD_RUIN[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 9, 0xbf, 0x3b, 0, -6));
    BLD_RUIN[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 9, 0x12a, 0x3b, 0, -6));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(bt);
  }

  bt = 0xb1;
  if (grab) {
    lbm = grabLbmTR(0x1ed);
    BLD_NORMAL[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 0x7e, 0x6e, 0xb0, -10, -6));
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 0x7e, 0xc9, 0xb0, -10, -6));
    BLD_NORMAL[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 0x7e, 0x124, 0xb0, -10, -6));
    BLD_NORMAL[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 0x45, 0x6e, 0x77, -10, -6));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 0x45, 0xc9, 0x77, -10, -6));
    BLD_NORMAL[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 0x45, 0x124, 0x77, -10, -6));
    BLD_NORMAL[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 1, 0x6e, 0x3d, -10, 4));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 1, 0xc9, 0x3d, -10, 4));
    BLD_NORMAL[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 1, 0x124, 0x3d, -10, 4));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1ee);
    BLD_RUIN[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 0x7e, 0x6e, 0xb0, -10, -6));
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 0x7e, 0xc9, 0xb0, -10, -6));
    BLD_RUIN[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 0x7e, 0x124, 0xb0, -10, -6));
    BLD_RUIN[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 0x45, 0x6e, 0x77, -10, -6));
    BLD_RUIN[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 0x45, 0xc9, 0x77, -10, -6));
    BLD_RUIN[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 0x45, 0x124, 0x77, -10, -6));
    BLD_RUIN[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x1b, 1, 0x6e, 0x3d, -10, 4));
    BLD_RUIN[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x76, 1, 0xc9, 0x3d, -10, 4));
    BLD_RUIN[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd1, 1, 0x124, 0x3d, -10, 4));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(bt);
  }

  bt = 0xb4;
  if (grab) {
    grabBldLbm(0x1d9, 0x1da, bt);
  } else {
    stshStubifyBld(bt);
  }

  bt = 0xb7;
  if (grab) {
    lbm = grabLbmTR(0x1db);
    BLD_NORMAL[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x4b, 0x55, 0x73, 0, -15));
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x4b, 0xbf, 0x73, 0, -15));
    BLD_NORMAL[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x4b, 0x12a, 0x73, 0, -15));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1dc);
    BLD_RUIN[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x4b, 0x55, 0x73, 0, -15));
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x4b, 0xbf, 0x73, 0, -15));
    BLD_RUIN[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x4b, 0x12a, 0x73, 0, -15));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[bt][0] = stshAllocStub();
    BLD_NORMAL[bt][1] = stshAllocStub();
    BLD_NORMAL[bt][2] = stshAllocStub();
    BLD_RUIN[bt][0] = stshAllocStub();
    BLD_RUIN[bt][1] = stshAllocStub();
    BLD_RUIN[bt][2] = stshAllocStub();
  }

  bt = 0xb8;
  if (grab) {
    lbm = grabLbmTR(0x1f2);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x32, 0xbf, 0x73, -4, 9));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1f3);
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x32, 0xbf, 0x73, -4, 9));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[bt][1] = stshAllocStub();
    BLD_RUIN[bt][1] = stshAllocStub();
  }
  BLD_NORMAL[bt][0] = BLD_NORMAL[bt][1];
  BLD_NORMAL[bt][2] = BLD_NORMAL[bt][1];
  BLD_RUIN[bt][0] = BLD_RUIN[bt][1];
  BLD_RUIN[bt][2] = BLD_RUIN[bt][1];
  bldGfxCopyRow(0xb8, 0xb9);
  bldGfxCopyRow(0xb8, 0xba);
  bldGfxCopyRow(0xb8, 0xbb);
  bldGfxCopyRow(0xb8, 0xbc);
  bldGfxCopyRow(0xb8, 0xbd);
  bldGfxCopyRow(0xb8, 0xbe);

  bt = 0xbf;
  if (grab) {
    lbm = grabLbmTR(0x1d7);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6e, 0x97, 0xb9, 0xb4, -8, -26));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6e, 0x48, 0xb9, 0x73, -8, -12));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6e, 6, 0xb9, 0x3b, -8, -2));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1d8);
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6e, 0x97, 0xb9, 0xb4, -8, -26));
    BLD_RUIN[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6e, 0x48, 0xb9, 0x73, -8, -12));
    BLD_RUIN[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6e, 6, 0xb9, 0x3b, -8, -2));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[bt][1] = stshAllocStub();
    BLD_NORMAL[bt + 1][1] = stshAllocStub();
    BLD_NORMAL[bt + 2][1] = stshAllocStub();
    BLD_RUIN[bt][1] = stshAllocStub();
    BLD_RUIN[bt + 1][1] = stshAllocStub();
    BLD_RUIN[bt + 2][1] = stshAllocStub();
  }
  BLD_NORMAL[bt][0] = BLD_NORMAL[bt][1];
  BLD_NORMAL[bt][2] = BLD_NORMAL[bt][1];
  BLD_NORMAL[bt + 1][0] = BLD_NORMAL[bt + 1][1];
  BLD_NORMAL[bt + 1][2] = BLD_NORMAL[bt + 1][1];
  BLD_NORMAL[bt + 2][0] = BLD_NORMAL[bt + 2][1];
  BLD_NORMAL[bt + 2][2] = BLD_NORMAL[bt + 2][1];
  BLD_RUIN[bt][0] = BLD_RUIN[bt][1];
  BLD_RUIN[bt][2] = BLD_RUIN[bt][1];
  BLD_RUIN[bt + 1][0] = BLD_RUIN[bt + 1][1];
  BLD_RUIN[bt + 1][2] = BLD_RUIN[bt + 1][1];
  BLD_RUIN[bt + 2][0] = BLD_RUIN[bt + 2][1];
  BLD_RUIN[bt + 2][2] = BLD_RUIN[bt + 2][1];

  bt = 0xc2;
  if (grab) {
    lbm = grabLbmTR(0x1dd);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0x7c, 0xbf, 0xb7, 0, 3));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1de);
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0x7c, 0xbf, 0xb7, 0, 3));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[bt][1] = stshAllocStub();
    BLD_RUIN[bt][1] = stshAllocStub();
  }
  BLD_NORMAL[bt][0] = BLD_NORMAL[bt][1];
  BLD_NORMAL[bt][2] = BLD_NORMAL[bt][1];
  BLD_RUIN[bt][0] = BLD_RUIN[bt][1];
  BLD_RUIN[bt][2] = BLD_RUIN[bt][1];

  bt = 0xc3;
  if (grab) {
    lbm = grabLbmTR(0x1e7);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0x7e, 0xbf, 0xa6, 0, -15));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1e8);
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0x7e, 0xbf, 0xa6, 0, -15));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[bt][1] = stshAllocStub();
    BLD_RUIN[bt][1] = stshAllocStub();
  }
  BLD_NORMAL[bt][0] = BLD_NORMAL[bt][1];
  BLD_NORMAL[bt][2] = BLD_NORMAL[bt][1];
  BLD_RUIN[bt][0] = BLD_RUIN[bt][1];
  BLD_RUIN[bt][2] = BLD_RUIN[bt][1];

  bt = 0xc4;
  if (grab) {
    lbm = grabLbmTR(0x218);
    BLD_NORMAL[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd, 0x91, 0x63, 0xbb, 0, -16));
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x91, 0xc3, 0xbb, 0, -16));
    BLD_NORMAL[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 0x91, 0x124, 0xbb, 0, -16));
    BLD_NORMAL[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd, 0x4e, 0x63, 0x86, 0, -2));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x4e, 0xc3, 0x86, 0, -2));
    BLD_NORMAL[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 0x4e, 0x124, 0x86, 0, -2));
    BLD_NORMAL[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd, 1, 0x63, 0x3e, 0, 3));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 1, 0xc3, 0x3e, 0, 3));
    BLD_NORMAL[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 1, 0x124, 0x3e, 0, 3));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x219);
    BLD_RUIN[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd, 0x91, 0x63, 0xbb, 0, -16));
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x91, 0xc3, 0xbb, 0, -16));
    BLD_RUIN[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 0x91, 0x124, 0xbb, 0, -16));
    BLD_RUIN[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd, 0x4e, 0x63, 0x86, 0, -2));
    BLD_RUIN[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x4e, 0xc3, 0x86, 0, -2));
    BLD_RUIN[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 0x4e, 0x124, 0x86, 0, -2));
    BLD_RUIN[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd, 1, 0x63, 0x3e, 0, 3));
    BLD_RUIN[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 1, 0xc3, 0x3e, 0, 3));
    BLD_RUIN[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcc, 1, 0x124, 0x3e, 0, 3));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(bt);
  }

  bt += 3;                      /* dead: the original steps past the 0xc4 rows, then reloads */
  bt = 0xc7;
  if (grab) {
    lbm = grabLbmTR(0x1ef);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x47, 0x3b, 0xee, 0x81, -10, 1));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1f0);
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x47, 0x3b, 0xee, 0x81, -10, 1));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[bt][1] = stshAllocStub();
    BLD_RUIN[bt][1] = stshAllocStub();
  }
  BLD_NORMAL[bt][0] = BLD_NORMAL[bt][1];
  BLD_NORMAL[bt][2] = BLD_NORMAL[bt][1];
  BLD_RUIN[bt][0] = BLD_RUIN[bt][1];
  BLD_RUIN[bt][2] = BLD_RUIN[bt][1];

  bt = 0xc8;
  if (grab) {
    lbm = grabLbmTR(0x1d5);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 9, 0x76, 0x5c, 0xb7, 0, 9));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x76, 0xbf, 0xb7, 0, 9));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcf, 0x76, 0x123, 0xb7, 0, 9));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1d6);
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 9, 0x76, 0x5c, 0xb7, 0, 9));
    BLD_RUIN[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x76, 0xbf, 0xb7, 0, 9));
    BLD_RUIN[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcf, 0x76, 0x123, 0xb7, 0, 9));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[bt][1] = stshAllocStub();
    BLD_NORMAL[bt + 1][1] = stshAllocStub();
    BLD_NORMAL[bt + 2][1] = stshAllocStub();
    BLD_RUIN[bt][1] = stshAllocStub();
    BLD_RUIN[bt + 1][1] = stshAllocStub();
    BLD_RUIN[bt + 2][1] = stshAllocStub();
  }
  bldGfxSpread3Rows(bt);

  bt = 0xcb;
  if (grab) {
    lbm = grabLbmTR(0x1df);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x8c, 0x55, 0xb4, 0, -15));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x4b, 0x55, 0x73, 0, -15));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x13, 0x55, 0x3b, 0, -15));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1e0);
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x8c, 0x55, 0xb4, 0, -15));
    BLD_RUIN[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x4b, 0x55, 0x73, 0, -15));
    BLD_RUIN[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x13, 0x55, 0x3b, 0, -15));
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[bt][1] = stshAllocStub();
    BLD_NORMAL[bt + 1][1] = stshAllocStub();
    BLD_NORMAL[bt + 2][1] = stshAllocStub();
    BLD_RUIN[bt][1] = stshAllocStub();
    BLD_RUIN[bt + 1][1] = stshAllocStub();
    BLD_RUIN[bt + 2][1] = stshAllocStub();
  }
  bldGfxSpread3Rows(bt);

  bt = 0xce;
  if (grab) {
    lbm = grabLbmTR(0x1e6);
    BLD_NORMAL[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x85, 0x5d, 0xb3, 0, -9));
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0x85, 0xc0, 0xb3, 0, -9));
    BLD_NORMAL[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x85, 0x130, 0xb3, 0, -9));
    BLD_NORMAL[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x44, 0x5d, 0x72, 0, -9));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0x44, 0xc0, 0x72, 0, -9));
    BLD_NORMAL[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x44, 0x130, 0x72, 0, -9));
    BLD_NORMAL[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0xc, 0x5d, 0x3a, 0, -9));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0xc, 0xc0, 0x3a, 0, -9));
    BLD_NORMAL[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0xc, 0x130, 0x3a, 0, -9));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1f1);
    BLD_RUIN[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x85, 0x5d, 0xb3, 0, -9));
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0x85, 0xc0, 0xb3, 0, -9));
    BLD_RUIN[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x85, 0x130, 0xb3, 0, -9));
    BLD_RUIN[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x44, 0x5d, 0x72, 0, -9));
    BLD_RUIN[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0x44, 0xc0, 0x72, 0, -9));
    BLD_RUIN[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x44, 0x130, 0x72, 0, -9));
    BLD_RUIN[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0xc, 0x5d, 0x3a, 0, -9));
    BLD_RUIN[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0xc, 0xc0, 0x3a, 0, -9));
    BLD_RUIN[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0xc, 0x130, 0x3a, 0, -9));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(bt);
  }

  bt = 0xd1;
  if (grab) {
    lbm = grabLbmTR(0x1e1);
    BLD_NORMAL[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x8c, 0x55, 0xb4, -3, -14));
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x8c, 0xbf, 0xb4, -3, -14));
    BLD_NORMAL[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x8c, 0x12a, 0xb4, -3, -14));
    BLD_NORMAL[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x4b, 0x55, 0x73, -3, -14));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x4b, 0xbf, 0x73, -3, -14));
    BLD_NORMAL[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x4b, 0x12a, 0x73, -3, -14));
    BLD_NORMAL[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x13, 0x55, 0x3b, -3, -14));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x13, 0xbf, 0x3b, -3, -14));
    BLD_NORMAL[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x13, 0x12a, 0x3b, -3, -14));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1e2);
    BLD_RUIN[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x8c, 0x55, 0xb4, -3, -14));
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x8c, 0xbf, 0xb4, -3, -14));
    BLD_RUIN[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x8c, 0x12a, 0xb4, -3, -14));
    BLD_RUIN[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x4b, 0x55, 0x73, -3, -14));
    BLD_RUIN[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x4b, 0xbf, 0x73, -3, -14));
    BLD_RUIN[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x4b, 0x12a, 0x73, -3, -14));
    BLD_RUIN[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x13, 0x55, 0x3b, -3, -14));
    BLD_RUIN[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x13, 0xbf, 0x3b, -3, -14));
    BLD_RUIN[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x13, 0x12a, 0x3b, -3, -14));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(bt);
  }

  bt = 0xd4;
  if (grab) {
    lbm = grabLbmTR(0x1e3);
    BLD_NORMAL[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x85, 0x55, 0xc0, -10, 5));
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x85, 0xbf, 0xc0, -10, 5));
    BLD_NORMAL[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x85, 0x12a, 0xc0, -10, 5));
    BLD_NORMAL[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x49, 0x55, 0x84, -10, 5));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x49, 0xbf, 0x84, -10, 5));
    BLD_NORMAL[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x49, 0x12a, 0x84, -10, 5));
    BLD_NORMAL[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0xd, 0x55, 0x48, -10, 5));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0xd, 0xbf, 0x48, -10, 5));
    BLD_NORMAL[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0xd, 0x12a, 0x48, -10, 5));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(0x1e4);
    BLD_RUIN[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x85, 0x55, 0xc0, -10, 5));
    BLD_RUIN[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x85, 0xbf, 0xc0, -10, 5));
    BLD_RUIN[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x85, 0x12a, 0xc0, -10, 5));
    BLD_RUIN[bt + 1][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x49, 0x55, 0x84, -10, 5));
    BLD_RUIN[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x49, 0xbf, 0x84, -10, 5));
    BLD_RUIN[bt + 1][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x49, 0x12a, 0x84, -10, 5));
    BLD_RUIN[bt + 2][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0xd, 0x55, 0x48, -10, 5));
    BLD_RUIN[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0xd, 0xbf, 0x48, -10, 5));
    BLD_RUIN[bt + 2][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0xd, 0x12a, 0x48, -10, 5));
    stgFreeTmp(lbm);
  } else {
    stshStubifyBld(bt);
  }

  bt = 0xd7;
  if (grab) {
    grabBldLbm(0x1fa, 0x1fb, bt);
  } else {
    stshStubifyBld(bt);
  }
}
