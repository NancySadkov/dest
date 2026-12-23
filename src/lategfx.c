/*
 * lategfx.c, overlay 46 - the building graphics of building types 0xab..0xd9.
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

  bt = BT_ARROWMAKERS_SHOP;
  if (grab) {
    lbm = grabLbmTR(STASH_ELFARRO1_LBM);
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
    lbm = grabLbmTR(STASH_ELFARRO2_LBM);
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

  bt = BT_STEAM_BATH;
  if (grab) {
    lbm = grabLbmTR(STASH_CLEBATH1_LBM);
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
    lbm = grabLbmTR(STASH_CLEBATH2_LBM);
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

  bt = BT_BRICK_KILN;
  if (grab) {
    lbm = grabLbmTR(STASH_DWFMAS01_LBM);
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
    lbm = grabLbmTR(STASH_DWFMAS02_LBM);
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

  bt = BT_JEWELER;
  if (grab) {
    grabBldLbm(STASH_MAGJWL01_LBM, STASH_MAGJWL02_LBM, bt);
  } else {
    stshStubifyBld(bt);
  }

  bt = BT_GLASSWORKS;
  if (grab) {
    lbm = grabLbmTR(STASH_THFGLS01_LBM);
    BLD_NORMAL[bt][0] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x4b, 0x55, 0x73, 0, -15));
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x4b, 0xbf, 0x73, 0, -15));
    BLD_NORMAL[bt][2] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xd7, 0x4b, 0x12a, 0x73, 0, -15));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_THFGLS02_LBM);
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

  bt = BT_FIGHTER_OUTPOST;
  if (grab) {
    lbm = grabLbmTR(STASH_GENOUTP1_LBM);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x32, 0xbf, 0x73, -4, 9));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_GENOUTP2_LBM);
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
  bldGfxCopyRow(BT_FIGHTER_OUTPOST, BT_MAGE_OUTPOST);
  bldGfxCopyRow(BT_FIGHTER_OUTPOST, BT_CLERIC_OUTPOST);
  bldGfxCopyRow(BT_FIGHTER_OUTPOST, BT_THIEF_OUTPOST);
  bldGfxCopyRow(BT_FIGHTER_OUTPOST, BT_DWARF_OUTPOST);
  bldGfxCopyRow(BT_FIGHTER_OUTPOST, BT_ELF_OUTPOST);
  bldGfxCopyRow(BT_FIGHTER_OUTPOST, BT_HALFLING_OUTPOST);

  bt = BT_MONEY_DEALERS_SHOP;
  if (grab) {
    lbm = grabLbmTR(STASH_GENBNK01_LBM);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6e, 0x97, 0xb9, 0xb4, -8, -26));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6e, 0x48, 0xb9, 0x73, -8, -12));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6e, 6, 0xb9, 0x3b, -8, -2));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_GENBNK02_LBM);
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

  bt = BT_FORESTERS_CAMP;
  if (grab) {
    lbm = grabLbmTR(STASH_GENCMP01_LBM);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0x7c, 0xbf, 0xb7, 0, 3));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_GENCMP02_LBM);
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

  bt = BT_BUILDERS_HALL;
  if (grab) {
    lbm = grabLbmTR(STASH_GENTRAD1_LBM);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6b, 0x7e, 0xbf, 0xa6, 0, -15));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_GENTRAD2_LBM);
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

  bt = BT_TRADING_POST;
  if (grab) {
    lbm = grabLbmTR(STASH_GENBAZR1_LBM);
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
    lbm = grabLbmTR(STASH_GENBAZR2_LBM);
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
  bt = BT_ARENA;
  if (grab) {
    lbm = grabLbmTR(STASH_GENAREN1_LBM);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x47, 0x3b, 0xee, 0x81, -10, 1));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_GENAREN2_LBM);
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

  bt = BT_WOODCARVER;
  if (grab) {
    lbm = grabLbmTR(STASH_ELFWOOD1_LBM);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 9, 0x76, 0x5c, 0xb7, 0, 9));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0x6c, 0x76, 0xbf, 0xb7, 0, 9));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 0xcf, 0x76, 0x123, 0xb7, 0, 9));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_ELFWOOD2_LBM);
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

  bt = BT_BREAD_SHOP;
  if (grab) {
    lbm = grabLbmTR(STASH_HAFBAK01_LBM);
    BLD_NORMAL[bt][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x8c, 0x55, 0xb4, 0, -15));
    BLD_NORMAL[bt + 1][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x4b, 0x55, 0x73, 0, -15));
    BLD_NORMAL[bt + 2][1] = stshStoreFile(stshRleCutHotspot(PIXELS(lbm), 2, 0x13, 0x55, 0x3b, 0, -15));
    stgFreeTmp(lbm);
    lbm = grabLbmTR(STASH_HAFBAK02_LBM);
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

  bt = BT_DICE_DEN;
  if (grab) {
    lbm = grabLbmTR(STASH_THFGAM01_LBM);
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
    lbm = grabLbmTR(STASH_THFGAM02_LBM);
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

  bt = BT_CLERKS_OFFICE;
  if (grab) {
    lbm = grabLbmTR(STASH_CLESCR01_LBM);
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
    lbm = grabLbmTR(STASH_CLESCR02_LBM);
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

  bt = BT_APOTHECARY;
  if (grab) {
    lbm = grabLbmTR(STASH_MAGMIL01_LBM);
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
    lbm = grabLbmTR(STASH_MAGMIL02_LBM);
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

  bt = BT_LEATHERWORKS;
  if (grab) {
    grabBldLbm(STASH_FIGFRG01_LBM, STASH_FIGFRG02_LBM, bt);
  } else {
    stshStubifyBld(bt);
  }
}
