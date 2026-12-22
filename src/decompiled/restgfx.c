/*
 * restgfx.c, overlay 48 - the second asset loader: building graphics of types 0xda..0xf7, the panel,
 * button, font, cursor, construction-site, worker, landscape and screen graphics, then the
 * audio, sprite and text resources.
 * original: 81b9:0000 - 81b9:464d (4 functions)
 *
 * While the stash is built (`grab`) every picture is cut from its LBM, RLE-encoded and stored in
 * the stash file; on a normal start the same slots only get record stubs (stshAllocStub) that
 * the stash index read from disk fills in.  The order of the calls is the order of the records
 * in the stash, so both passes must visit the slots in exactly the same order.
 */
#include "recovered.h"

/* The building graphics: per building type a row of three cuts (left, middle, right). */
#define BLD_NORMAL          ((void far * (far *)[3])BldGfxNormal)
#define BLD_RUIN            ((void far * (far *)[3])BldGfxRuin)

/* The pixels of a loaded LBM picture. */
#define PIXELS(lbm)         FAR_T_AS(unsigned char, (lbm)->aptr)

/* A stash record kept in an (Ofs, Seg) word pair. */
#define STORED(ofsWord)     FAR_T_AS(void, ofsWord)

/* Cut a rectangle of an LBM and store it: plain RLE, or RLE with a hot-spot offset. */
#define STORE_CUT(lbm, x0, y0, x1, y1) \
  stshStoreFile(stshRleCut(PIXELS(lbm), x0, y0, x1, y1))
#define STORE_SPRITE(lbm, x0, y0, x1, y1, ox, oy) \
  stshStoreFile(stshRleCutHotspot(PIXELS(lbm), x0, y0, x1, y1, ox, oy))

/* Store the 256-colour palette of an LBM. */
#define STORE_PALETTE(lbm)  stshWrite((lbm)->cmap, 0x300)

/* One landscape panorama: the left and right halves of a 640-pixel-wide LBM (its colours moved
   to the range reserved for them) and the 48 colours 0xa0..0xcf of its palette. */
#define GRAB_LANDSCAPE(file, left, colors, right) \
  lbm = grabLbm(file, 0, 0); \
  stshUniqueColorsRemap(lbm); \
  STORED(left) = STORE_CUT(lbm, 0, 0, 0x13f, 0x3b); \
  STORED(colors) = stshWrite(&lbm->cmap[0xa0 * 3], 0x30 * 3); \
  stgFreeTmp(lbm); \
  lbm = grabLbm(file, 0x140, 0); \
  stshUniqueColorsRemap(lbm); \
  STORED(right) = STORE_CUT(lbm, 0, 0, 0x13f, 0x3b); \
  stgFreeTmp(lbm)

#define STUB_LANDSCAPE(left, colors, right) \
  STORED(left) = stshAllocStub(); \
  STORED(colors) = stshAllocStub(); \
  STORED(right) = stshAllocStub()



/* 81b9:0000 */

/* Store (or stub) the 34 help and advisor text files. */
void stshInitTxtFiles(char grab)
{
  char far *names[34] = {
    "help0.txt", "help1.txt", "help2.txt", "help3.txt", "help4.txt", "help5.txt",
    "help6.txt", "help7.txt", "text1.txt", "text2.txt", "text3.txt", "text4.txt",
    "text5.txt", "text6.txt", "house1.txt", "house2.txt", "house3.txt", "house4.txt",
    "house5.txt", "hung1.txt", "hung2.txt", "hung3.txt", "hung4.txt", "hung5.txt",
    "incom1.txt", "incom2.txt", "incom3.txt", "incom4.txt", "incom5.txt", "cflow1.txt",
    "cflow2.txt", "cflow3.txt", "cflow4.txt", "cflow5.txt"
  };
  unsigned char i;

  for (i = 0; i < 34; i++) {
    if (grab) {
      GTxtHandles[i] = stshStoreDosFile(names[i], 0);
    } else {
      GTxtHandles[i] = stshAllocStub();
    }
  }
}


/* 81b9:0086 */

void init_remainingAssets(char grab)
{
  font_t far *font;
  stg_tmp_t far *lbm;
  int16_t i;
  uint16_t bt;                      /* the first building type (row) of the current block */

  /* Building types 0xda..0xe2 and 0xe3..0xeb: one cut per type, used for all three columns. */
  bt = BT_HUT_1;
  if (grab) {
    grabBldMiddleCells(bt, STASH_EVLRES01_LBM, STASH_EVLRES02_LBM);
  } else {
    stshStubBldMiddleCells(bt);
  }
  bldGfxSpread3Rows(bt);
  bldGfxSpread3Rows(bt + 3);
  bldGfxSpread3Rows(bt + 6);

  bt = BT_HUT_4;
  if (grab) {
    grabBldMiddleCells(bt, STASH_EVLRES03_LBM, STASH_EVLRES04_LBM);
  } else {
    stshStubBldMiddleCells(bt);
  }
  bldGfxSpread3Rows(bt);
  bldGfxSpread3Rows(bt + 3);
  bldGfxSpread3Rows(bt + 6);

  /* Building types 0xec..0xee: three cuts side by side in one LBM. */
  bt = BT_SMALL_TOWER_2;
  if (grab) {
    lbm = grabLbmTR(STASH_EVLTOW01_LBM);
  }
  for (i = 0; i < 3; i++) {
    if (grab) {
      BLD_NORMAL[bt + i][1] =
          STORE_SPRITE(lbm, i * 100 + 0x14, 0x21, i * 100 + 0x63, 0x74, 0xa, 0x1c);
    } else {
      BLD_NORMAL[bt + i][1] = stshAllocStub();
    }
    BLD_NORMAL[bt + i][0] = BLD_NORMAL[bt + i][1];
    BLD_NORMAL[bt + i][2] = BLD_NORMAL[bt + i][1];
  }
  if (grab) {
    stgFreeTmp(lbm);
  }
  if (grab) {
    lbm = grabLbmTR(STASH_EVLTOW02_LBM);
  }
  for (i = 0; i < 3; i++) {
    if (grab) {
      BLD_RUIN[bt + i][1] =
          STORE_SPRITE(lbm, i * 100 + 0x14, 0x21, i * 100 + 0x63, 0x74, 0xa, 0x1c);
    } else {
      BLD_RUIN[bt + i][1] = stshAllocStub();
    }
  }
  if (grab) {
    stgFreeTmp(lbm);
  }
  bldGfxSpread3Rows(bt);

  /* Building types 0xef..0xf7: as 0xda, without ruins. */
  bt = BT_RUIN_1;
  if (grab) {
    lbm = grabLbmTR(STASH_EVLRUIN1_LBM);
    BLD_NORMAL[bt + 8][1] = STORE_SPRITE(lbm, 0, 0x82, 0x63, 0xc2, 0x1a, -1);
    BLD_NORMAL[bt + 7][1] = STORE_SPRITE(lbm, 0x64, 0x82, 0xc7, 0xc2, 0x1a, -1);
    BLD_NORMAL[bt + 6][1] = STORE_SPRITE(lbm, 0xc8, 0x82, 0x12b, 0xc2, 0x1a, -1);
    BLD_NORMAL[bt + 5][1] = STORE_SPRITE(lbm, 0, 0x41, 0x63, 0x81, 0x1a, -1);
    BLD_NORMAL[bt + 4][1] = STORE_SPRITE(lbm, 0x64, 0x41, 0xc7, 0x81, 0x1a, -1);
    BLD_NORMAL[bt + 3][1] = STORE_SPRITE(lbm, 0xc8, 0x41, 0x12b, 0x81, 0x1a, -1);
    BLD_NORMAL[bt + 2][1] = STORE_SPRITE(lbm, 0, 0, 0x63, 0x40, 0x1a, -1);
    BLD_NORMAL[bt + 1][1] = STORE_SPRITE(lbm, 0x64, 0, 0xc7, 0x40, 0x1a, -1);
    BLD_NORMAL[bt][1] = STORE_SPRITE(lbm, 0xc8, 0, 0x12b, 0x40, 0x1a, -1);
    stgFreeTmp(lbm);
  } else {
    BLD_NORMAL[bt + 8][1] = stshAllocStub();
    BLD_NORMAL[bt + 7][1] = stshAllocStub();
    BLD_NORMAL[bt + 6][1] = stshAllocStub();
    BLD_NORMAL[bt + 5][1] = stshAllocStub();
    BLD_NORMAL[bt + 4][1] = stshAllocStub();
    BLD_NORMAL[bt + 3][1] = stshAllocStub();
    BLD_NORMAL[bt + 2][1] = stshAllocStub();
    BLD_NORMAL[bt + 1][1] = stshAllocStub();
    BLD_NORMAL[bt][1] = stshAllocStub();
  }
  bldGfxSpread3Rows(bt);
  bldGfxSpread3Rows(bt + 3);
  bldGfxSpread3Rows(bt + 6);

  /* Building type 0 has no graphics. */
  for (i = 0; i < 3; i++) {
    BLD_NORMAL[0][i] = 0;
  }

  /* The agent window panel and the game menu. */
  if (grab) {
    lbm = grabLbmTR(STASH_NWPANEL2_LBM);
    STORED(nwpanel2Cut1Ofs) = STORE_SPRITE(lbm, 0xc, 7, 0xde, 0x96, -0xc, -7);
    STORED(GMenuGfxOfs) = STORE_CUT(lbm, 0xef, 7, 0x134, 0x36);
    stgFreeTmp(lbm);
  } else {
    STORED(nwpanel2Cut1Ofs) = stshAllocStub();
    STORED(GMenuGfxOfs) = stshAllocStub();
  }

  /* The special colours (sampled from the triangles picture) and the triangles. */
  if (grab) {
    lbm = grabLbmTR(STASH_TRIANGLS_LBM);
    SpecialColors[0] = PIXELS(lbm)[0x664a];
    SpecialColors[1] = PIXELS(lbm)[0x6f21];
    SpecialColors[2] = PIXELS(lbm)[0x7416];
    SpecialColors[3] = PIXELS(lbm)[0x5ecf];
    SpecialColors[4] = PIXELS(lbm)[0x6f1f];
    SpecialColors[5] = PIXELS(lbm)[0x664c];
    SpecialColors[6] = PIXELS(lbm)[0x933e];
    SpecialColors[7] = PIXELS(lbm)[0x936e];
    STORED(specialColorsOfs) = stshWrite(SpecialColors, 8);
    STORED(trianglsCut1Ofs) = STORE_CUT(lbm, 0xea, 0x40, 0x13a, 0x78);
    STORED(trianglsCut2Ofs) = STORE_CUT(lbm, 0xd0, 0x9e, 0xe4, 0xb0);
    STORED(trianglsCut3Ofs) = STORE_CUT(lbm, 0xb3, 0xb4, 0xc6, 0xc4);
    STORED(trianglsCut4Ofs) = STORE_CUT(lbm, 0xcf, 0xb4, 0xe2, 0xc4);
    STORED(trianglsCut5Ofs) = STORE_CUT(lbm, 0x26, 0xb5, 0x39, 0xc4);
    STORED(trianglsCut6Ofs) = STORE_CUT(lbm, 9, 0xb5, 0x18, 0xc4);
    stgFreeTmp(lbm);
  } else {
    STORED(specialColorsOfs) = stshAllocStub();
    STORED(trianglsCut1Ofs) = stshAllocStub();
    STORED(trianglsCut2Ofs) = stshAllocStub();
    STORED(trianglsCut3Ofs) = stshAllocStub();
    STORED(trianglsCut4Ofs) = stshAllocStub();
    STORED(trianglsCut5Ofs) = stshAllocStub();
    STORED(trianglsCut6Ofs) = stshAllocStub();
  }

  if (grab) {
    lbm = grabLbmTR(STASH_PANEL01_LBM);
    STORED(panel01Cut1Ofs) = STORE_CUT(lbm, 0xf5, 0x74, 0x10b, 0x80);
    STORED(panel01Cut2Ofs) = STORE_CUT(lbm, 0x124, 0x72, 0x13a, 0x85);
    STORED(panel01Cut3Ofs) = STORE_CUT(lbm, 0xdd, 0x9d, 0xe4, 0xc6);
    stgFreeTmp(lbm);
  } else {
    STORED(panel01Cut1Ofs) = stshAllocStub();
    STORED(panel01Cut2Ofs) = stshAllocStub();
    STORED(panel01Cut3Ofs) = stshAllocStub();
  }

  /* The main panel. */
  if (grab) {
    lbm = grabLbm(STASH_NWPANEL1_LBM, 0, 0);
    FAR_T_AS(void, Lbm_nwpanel1) = STORE_PALETTE(lbm);
    STORED(nwpanel1Cut1Ofs) = STORE_CUT(lbm, 0xe6, 0x39, 0x13a, 0x71);
    STORED(fullScreenGfxOfs) = STORE_CUT(lbm, 0, 0, 0x13f, 0xc7);
    FAR_T_AS(void, FontHandle) = STORE_CUT(lbm, 0x1d, 0x9c, 0xcf, 0xc7);
    STORED(nwpanel1Cut2Ofs) = STORE_CUT(lbm, 9, 0xb5, 0x1c, 0xc4);
    STORED(nwpanel1Cut3Ofs) = STORE_CUT(lbm, 0xdf, 8, 0xed, 0x32);
    STORED(nwpanel1Cut4Ofs) = STORE_CUT(lbm, 6, 0x9c, 0x1c, 0xab);
    STORED(nwpanel1Cut5Ofs) = STORE_CUT(lbm, 0xd0, 0x9d, 0xe5, 0xc6);
    stgFreeTmp(lbm);
  } else {
    FAR_T_AS(void, Lbm_nwpanel1) = stshAllocStub();
    STORED(nwpanel1Cut1Ofs) = stshAllocStub();
    STORED(fullScreenGfxOfs) = stshAllocStub();
    FAR_T_AS(void, FontHandle) = stshAllocStub();
    STORED(nwpanel1Cut2Ofs) = stshAllocStub();
    STORED(nwpanel1Cut3Ofs) = stshAllocStub();
    STORED(nwpanel1Cut4Ofs) = stshAllocStub();
    STORED(nwpanel1Cut5Ofs) = stshAllocStub();
  }

  /* The four cross-hair frames, plain and with a hot spot. */
  if (grab) {
    lbm = grabLbm(STASH_STAR_LBM, 0, 0);
    for (i = 0; i < 4; i++) {
      FAR_T_AS(void, CrossBlitGfx[i]) = STORE_CUT(lbm, i * 14, 0x2e, i * 14 + 0xd, 0x37);
      crossBlitType2[i] = STORE_SPRITE(lbm, i * 14, 0x10, i * 14 + 0xd, 0x18, 6, 4);
    }
    stgFreeTmp(lbm);
  } else {
    for (i = 0; i < 4; i++) {
      FAR_T_AS(void, CrossBlitGfx[i]) = stshAllocStub();
      crossBlitType2[i] = stshAllocStub();
    }
  }

  /* The construction sites and the worker animations. */
  if (grab) {
    lbm = grabLbm(STASH_CSITE1_LBM_2, 0, 0);
    for (i = 0; i < 6; i++) {
      csite1[i] = STORE_SPRITE(lbm, 8, i * 32 + 0xa, 0x3f, i * 32 + 0x24, 0, 0);
    }
    for (i = 0; i < 6; i++) {
      csite1[i + 6] = STORE_SPRITE(lbm, 0x55, i * 32 + 0xa, 0x8c, i * 32 + 0x24, 0, 0);
    }
    for (i = 0; i < 6; i++) {
      csite1[i + 12] = STORE_SPRITE(lbm, 0x9f, i * 32 + 0xa, 0xd6, i * 32 + 0x24, 0, 0);
    }
    for (i = 0; i < 5; i++) {
      csite1[i + 18] = STORE_SPRITE(lbm, 0xe5, i * 32 + 0xa, 0x11c, i * 32 + 0x24, 0, 0);
    }
    stgFreeTmp(lbm);

    lbm = grabLbm(STASH_CSITE2_LBM, 0, 0);
    for (i = 0; i < 3; i++) {
      csite2[i] = STORE_SPRITE(lbm, 0, i * 61 + 0x11, 0x68, i * 61 + 0x49, 0, -0x3c);
    }
    for (i = 0; i < 3; i++) {
      csite2[i + 3] = STORE_SPRITE(lbm, 0x6d, i * 61 + 0x11, 0xd5, i * 61 + 0x49, 0, -0x3c);
    }
    for (i = 0; i < 3; i++) {
      csite2[i + 6] = STORE_SPRITE(lbm, 0xd7, i * 61 + 0x11, 0x13f, i * 61 + 0x49, 0, -0x3c);
    }
    stgFreeTmp(lbm);

    lbm = grabLbm(STASH_CSITE3_LBM, 0, 0);
    for (i = 0; i < 3; i++) {
      csite2[i + 9] = STORE_SPRITE(lbm, 0, i * 61 + 0x11, 0x68, i * 61 + 0x49, 0, -0x3c);
    }
    for (i = 0; i < 3; i++) {
      csite2[i + 12] = STORE_SPRITE(lbm, 0x6d, i * 61 + 0x11, 0xd5, i * 61 + 0x49, 0, -0x3c);
    }
    stgFreeTmp(lbm);

    lbm = grabLbm(STASH_CSITE4_LBM, 0, 0);
    for (i = 0; i < 3; i++) {
      csite2[i + 15] = STORE_SPRITE(lbm, 0, i * 61 + 0x11, 0x68, i * 61 + 0x49, 0, -0x3c);
    }
    for (i = 0; i < 3; i++) {
      csite2[i + 18] = STORE_SPRITE(lbm, 0x6d, i * 61 + 0x11, 0xd5, i * 61 + 0x49, 0, -0x3c);
    }
    for (i = 0; i < 3; i++) {
      csite2[i + 21] = STORE_SPRITE(lbm, 0xd7, i * 61 + 0x11, 0x13f, i * 61 + 0x49, 0, -0x3c);
    }
    stgFreeTmp(lbm);

    lbm = grabLbm(STASH_CSITE5_LBM, 0, 0);
    for (i = 0; i < 3; i++) {
      csite5[i] = STORE_SPRITE(lbm, 1, i * 61 + 0x11, 0x67, i * 61 + 0x49, -4, -0x3c);
    }
    for (i = 0; i < 3; i++) {
      csite5[i + 3] = STORE_SPRITE(lbm, 0x68, i * 61 + 0x11, 0xce, i * 61 + 0x49, -4, -0x3c);
    }
    for (i = 0; i < 3; i++) {
      csite5[i + 6] = STORE_SPRITE(lbm, 0xd1, i * 61 + 0x11, 0x137, i * 61 + 0x49, -4, -0x3c);
    }
    stgFreeTmp(lbm);

    lbm = grabLbm(STASH_CSITE6_LBM, 0, 0);
    for (i = 0; i < 3; i++) {
      csite5[i + 9] = STORE_SPRITE(lbm, 1, i * 61 + 0x11, 0x67, i * 61 + 0x49, -4, -0x3c);
    }
    for (i = 0; i < 3; i++) {
      csite5[i + 12] = STORE_SPRITE(lbm, 0x68, i * 61 + 0x11, 0xce, i * 61 + 0x49, -4, -0x3c);
    }
    for (i = 0; i < 3; i++) {
      csite5[i + 15] = STORE_SPRITE(lbm, 0xd1, i * 61 + 0x11, 0x137, i * 61 + 0x49, -4, -0x3c);
    }
    stgFreeTmp(lbm);

    lbm = grabLbm(STASH_CSITE7_LBM, 0, 0);
    for (i = 0; i < 3; i++) {
      csite5[i + 18] = STORE_SPRITE(lbm, 1, i * 61 + 0x11, 0x67, i * 61 + 0x49, -4, -0x3c);
    }
    for (i = 0; i < 3; i++) {
      csite5[i + 21] = STORE_SPRITE(lbm, 0x68, i * 61 + 0x11, 0xce, i * 61 + 0x49, -4, -0x3c);
    }
    for (i = 0; i < 3; i++) {
      csite5[i + 24] = STORE_SPRITE(lbm, 0xd1, i * 61 + 0x11, 0x137, i * 61 + 0x49, -4, -0x3c);
    }
    stgFreeTmp(lbm);

    lbm = grabLbm(STASH_CSITE8_LBM, 0, 0);
    for (i = 0; i < 3; i++) {
      csite5[i + 27] = STORE_SPRITE(lbm, 1, i * 61 + 0x11, 0x67, i * 61 + 0x49, -4, -0x3c);
    }
    for (i = 0; i < 2; i++) {
      csite5[i + 30] = STORE_SPRITE(lbm, 0x68, i * 61 + 0x11, 0xce, i * 61 + 0x49, -4, -0x3c);
    }
    stgFreeTmp(lbm);

    /* The workers: columns of 27-pixel-high frames. */
    lbm = grabLbm(STASH_TMSTRS_LBM, 0, 0);
    for (i = 0; i < 7; i++) {
      tmstrsSprites8[i] = STORE_SPRITE(lbm, 6, i * 27 + 8, 0x21, i * 27 + 0x13, 0, 0);
    }
    for (i = 0; i < 7; i++) {
      tmstrsSprites8[i + 7] = STORE_SPRITE(lbm, 0x23, i * 27 + 8, 0x3e, i * 27 + 0x13, 0, 0);
    }
    for (i = 0; i < 7; i++) {
      tmstrsSprites5[i] = STORE_SPRITE(lbm, 0x4c, i * 27 + 8, 0x58, i * 27 + 0x13, 0, 0);
    }
    for (i = 0; i < 7; i++) {
      tmstrsSprites5[i + 7] = STORE_SPRITE(lbm, 0x66, i * 27 + 8, 0x72, i * 27 + 0x13, 0, 0);
    }
    for (i = 0; i < 3; i++) {
      tmstrsSprites5[i + 14] = STORE_SPRITE(lbm, 0x80, i * 27 + 8, 0x8c, i * 27 + 0x13, 0, 0);
    }
    for (i = 0; i < 7; i++) {
      tmstrsSprites4[i] = STORE_SPRITE(lbm, 0x9a, i * 27 + 8, 0xa3, i * 27 + 0x13, 0, 0);
    }
    for (i = 0; i < 7; i++) {
      tmstrsSprites3[i] = STORE_SPRITE(lbm, 0xb8, i * 27 + 8, 0xb9, i * 27 + 0x13, 0, 0);
    }
    for (i = 0; i < 7; i++) {
      tmstrsSprites2[i] = STORE_SPRITE(lbm, 0xcf, i * 27 + 8, 0xdf, i * 27 + 0x13, 0, 0);
    }
    tmstrsSprites2[7] = STORE_SPRITE(lbm, 0xeb, 8, 0xfb, 0x13, 0, 0);
    for (i = 0; i < 5; i++) {
      tmstrsSprites1[i] = STORE_SPRITE(lbm, 0x10b, i * 27 + 8, 0x11e, i * 27 + 0x13, 0, 0);
    }
    stgFreeTmp(lbm);
  } else {
    for (i = 0; i < 23; i++) {
      csite1[i] = stshAllocStub();
    }
    for (i = 0; i < 24; i++) {
      csite2[i] = stshAllocStub();
    }
    for (i = 0; i < 32; i++) {
      csite5[i] = stshAllocStub();
    }
    for (i = 0; i < 14; i++) {
      tmstrsSprites8[i] = stshAllocStub();
    }
    for (i = 0; i < 17; i++) {
      tmstrsSprites5[i] = stshAllocStub();
    }
    for (i = 0; i < 7; i++) {
      tmstrsSprites4[i] = stshAllocStub();
    }
    for (i = 0; i < 7; i++) {
      tmstrsSprites3[i] = stshAllocStub();
    }
    for (i = 0; i < 8; i++) {
      tmstrsSprites2[i] = stshAllocStub();
    }
    for (i = 0; i < 5; i++) {
      tmstrsSprites1[i] = stshAllocStub();
    }
  }

  /* The lightning bolt frames. */
  if (grab) {
    lbm = grabLbm(STASH_BOLT_LBM, 0, 0);
  }
  for (i = 0; i < 4; i++) {
    if (grab) {
      BoltSprites[i] = STORE_SPRITE(lbm, i * 22, 0, i * 22 + 0x15, 0xe, 0xb, 7);
    } else {
      BoltSprites[i] = stshAllocStub();
    }
  }

  /* The fonts. */
  if (grab) {
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_GAMFONT1_LBM, 0, 0);
    STORED(gamfont1Cut1Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0xc7);
    stgFreeTmp(lbm);
  } else {
    STORED(gamfont1Cut1Ofs) = stshAllocStub();
  }
  if (grab) {
    lbm = grabLbm(STASH_DAVFONT_LBM, 0, 0);
    STORED(davfontCut1Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0xc7);
    stgFreeTmp(lbm);
  } else {
    STORED(davfontCut1Ofs) = stshAllocStub();
  }
  if (grab) {
    lbm = grabLbm(STASH_DAVFONT2_LBM, 0, 0);
    STORED(davfont2Cut1Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0x1b);
    stgFreeTmp(lbm);
  } else {
    STORED(davfont2Cut1Ofs) = stshAllocStub();
  }
  if (grab) {
    lbm = grabLbm(STASH_DEMFONT1_LBM, 0, 0);
    FontSize = 0;
    font = stshProcessFontSub(PIXELS(lbm));
    STORED(demfont1FontOfs) = stshWrite(font, FontSize);
    stgFreeTmp(lbm);
  } else {
    STORED(demfont1FontOfs) = stshAllocStub();
  }

  /* The talk window. */
  if (grab) {
    lbm = grabLbm(STASH_TALKWIN9_LBM, 0, 0);
    STORED(talkwin9Cut1Ofs) = STORE_SPRITE(lbm, 8, 3, 0xe2, 0xc2, -8, -3);
    STORED(talkwin9Cut2Ofs) = STORE_SPRITE(lbm, 0xdd, 0x9d, 0xe5, 0xc6, -0xdd, -0x9d);
    STORED(talkwin9Cut3Ofs) = STORE_SPRITE(lbm, 0xd0, 0xc3, 0xdf, 0xc7, -0xd0, -0xc3);
    STORED(talkwin9Cut4Ofs) = STORE_SPRITE(lbm, 8, 0x75, 0xe2, 0xc2, -8, -0x75);
    STORED(talkwin9Cut5Ofs) = STORE_PALETTE(lbm);
    stgFreeTmp(lbm);
  } else {
    STORED(talkwin9Cut1Ofs) = stshAllocStub();
    STORED(talkwin9Cut2Ofs) = stshAllocStub();
    STORED(talkwin9Cut3Ofs) = stshAllocStub();
    STORED(talkwin9Cut4Ofs) = stshAllocStub();
    STORED(talkwin9Cut5Ofs) = stshAllocStub();
  }

  /* The buttons. */
  if (grab) {
    lbm = grabLbm(STASH_BUTTON2_LBM, 0, 0);
    FAR_T_AS(void, LbxButton2) = STORE_CUT(lbm, 8, 5, 0x10, 0xa);
    stgFreeTmp(lbm);
  } else {
    FAR_T_AS(void, LbxButton2) = stshAllocStub();
  }
  if (grab) {
    lbm = grabLbm(STASH_BUTT01_LBM, 0, 0);
    STORED(butt01Cut1Ofs) = STORE_CUT(lbm, 0x10, 0x79, 0x39, 0x83);
    STORED(butt01Cut2Ofs) = STORE_CUT(lbm, 0x10, 0x86, 0x39, 0x90);
    STORED(butt01Cut3Ofs) = STORE_CUT(lbm, 0xea, 0x79, 0x12c, 0x83);
    STORED(butt01Cut4Ofs) = STORE_CUT(lbm, 0xea, 0x86, 0x12c, 0x90);
    STORED(butt01Cut5Ofs) = STORE_CUT(lbm, 0x99, 0x79, 0xe6, 0x83);
    STORED(butt01Cut6Ofs) = STORE_CUT(lbm, 0x99, 0x86, 0xe6, 0x90);
    stgFreeTmp(lbm);
  } else {
    STORED(butt01Cut1Ofs) = stshAllocStub();
    STORED(butt01Cut2Ofs) = stshAllocStub();
    STORED(butt01Cut3Ofs) = stshAllocStub();
    STORED(butt01Cut4Ofs) = stshAllocStub();
    STORED(butt01Cut5Ofs) = stshAllocStub();
    STORED(butt01Cut6Ofs) = stshAllocStub();
  }
  if (grab) {
    lbm = grabLbm(STASH_BUTTON1_LBM, 0, 0);
    STORED(button1Cut1Ofs) = STORE_CUT(lbm, 0x5e, 0x2f, 0x6c, 0x59);
    STORED(button1Cut2Ofs) = STORE_CUT(lbm, 0x72, 0x2f, 0x80, 0x59);
    STORED(button1Cut3Ofs) = STORE_CUT(lbm, 0xdf, 8, 0xed, 0x32);
    stgFreeTmp(lbm);
  } else {
    STORED(button1Cut1Ofs) = stshAllocStub();
    STORED(button1Cut2Ofs) = stshAllocStub();
    STORED(button1Cut3Ofs) = stshAllocStub();
  }

  /* The four three-layer backdrop scenes: background (palette and top strip), the left and right
     halves of the middle ground and of the foreground. */
  if (grab) {
    lbm = grabLbm(STASH_BACK03_LBM, 0, 0);
    STORED(back03Cut1Ofs) = STORE_PALETTE(lbm);
    STORED(back03Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0x50);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_MIDGRND5_LBM, 0, 0);
    STORED(midgrnd5Cut1Ofs) = STORE_CUT(lbm, 0, 0, 0xdb, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_MIDGRND5_LBM, 0xdc, 0);
    STORED(midgrnd5Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0xdb, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_STRONG4_LBM, 0, 0);
    STORED(strong4Cut1Ofs) = STORE_CUT(lbm, 0, 0, 0x117, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_STRONG4_LBM, 0x118, 0);
    STORED(strong4Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x117, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_MARBLE_LBM, 0, 0);
    STORED(marbleCut1Ofs) = STORE_PALETTE(lbm);
    STORED(marbleCut2Ofs) = STORE_CUT(lbm, 0, 0x90, 0x13f, 0xc7);
    FAR_T_AS(void, far_t_2000_d3e4) = STORE_CUT(lbm, 0, 0, 0x2f, 0xa);
    stgFreeTmp(lbm);
  } else {
    STORED(back03Cut1Ofs) = stshAllocStub();
    STORED(back03Cut2Ofs) = stshAllocStub();
    STORED(midgrnd5Cut1Ofs) = stshAllocStub();
    STORED(midgrnd5Cut2Ofs) = stshAllocStub();
    STORED(strong4Cut1Ofs) = stshAllocStub();
    STORED(strong4Cut2Ofs) = stshAllocStub();
    STORED(marbleCut1Ofs) = stshAllocStub();
    STORED(marbleCut2Ofs) = stshAllocStub();
    FAR_T_AS(void, far_t_2000_d3e4) = stshAllocStub();
  }
  if (grab) {
    lbm = grabLbm(STASH_BACK2_LBM, 0, 0);
    STORED(back2Cut1Ofs) = STORE_PALETTE(lbm);
    STORED(back2Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0x50);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_MIDL3_LBM, 0, 0);
    STORED(midl3Cut1Ofs) = STORE_CUT(lbm, 0, 0, 0xdb, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_MIDL3_LBM, 0xdc, 0);
    STORED(midl3Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0xdb, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_FRNT3_LBM, 0, 0);
    STORED(frnt3Cut1Ofs) = STORE_CUT(lbm, 0, 0, 0x117, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_FRNT3_LBM, 0x118, 0);
    STORED(frnt3Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x117, 0x8f);
    stgFreeTmp(lbm);
  } else {
    STORED(back2Cut1Ofs) = stshAllocStub();
    STORED(back2Cut2Ofs) = stshAllocStub();
    STORED(midl3Cut1Ofs) = stshAllocStub();
    STORED(midl3Cut2Ofs) = stshAllocStub();
    STORED(frnt3Cut1Ofs) = stshAllocStub();
    STORED(frnt3Cut2Ofs) = stshAllocStub();
  }
  if (grab) {
    lbm = grabLbm(STASH_WINREBG1_LBM, 0, 0);
    STORED(winrebg1Cut1Ofs) = STORE_PALETTE(lbm);
    STORED(winrebg1Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0x71);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_WINREMG2_LBM, 0, 0);
    STORED(winremg2Cut1Ofs) = STORE_CUT(lbm, 0, 0, 0xdb, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_WINREMG2_LBM, 0xdc, 0);
    STORED(winremg2Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0xdb, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_WINREFG1_LBM, 0, 0);
    STORED(winrefg1Cut1Ofs) = STORE_CUT(lbm, 0, 0, 0x117, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_WINREFG1_LBM, 0x118, 0);
    STORED(winrefg1Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x117, 0x8f);
    stgFreeTmp(lbm);
  } else {
    STORED(winrebg1Cut1Ofs) = stshAllocStub();
    STORED(winrebg1Cut2Ofs) = stshAllocStub();
    STORED(winremg2Cut1Ofs) = stshAllocStub();
    STORED(winremg2Cut2Ofs) = stshAllocStub();
    STORED(winrefg1Cut1Ofs) = stshAllocStub();
    STORED(winrefg1Cut2Ofs) = stshAllocStub();
  }
  if (grab) {
    lbm = grabLbm(STASH_CAPTBG2_LBM, 0, 0);
    STORED(captbg2Cut1Ofs) = STORE_PALETTE(lbm);
    STORED(captbg2Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0x71);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_CAPTMG3_LBM, 0, 0);
    STORED(captmg3Cut1Ofs) = STORE_CUT(lbm, 0, 0, 0xdb, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_CAPTMG3_LBM, 0xdc, 0);
    STORED(captmg3Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0xdb, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_CAPTFG1_LBM, 0, 0);
    STORED(captfg1Cut1Ofs) = STORE_CUT(lbm, 0, 0, 0x117, 0x8f);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_CAPTFG1_LBM, 0x118, 0);
    STORED(captfg1Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x117, 0x8f);
    stgFreeTmp(lbm);
  } else {
    STORED(captbg2Cut1Ofs) = stshAllocStub();
    STORED(captbg2Cut2Ofs) = stshAllocStub();
    STORED(captmg3Cut1Ofs) = stshAllocStub();
    STORED(captmg3Cut2Ofs) = stshAllocStub();
    STORED(captfg1Cut1Ofs) = stshAllocStub();
    STORED(captfg1Cut2Ofs) = stshAllocStub();
  }

  /* The nine landscape panoramas. */
  if (grab) {
    GRAB_LANDSCAPE(STASH_L1_LBM, l1Cut1Ofs, l1Cut2Ofs, l1Cut3Ofs);
    GRAB_LANDSCAPE(STASH_L4_LBM, l4Cut1Ofs, l4Cut2Ofs, l4Cut3Ofs);
    GRAB_LANDSCAPE(STASH_L7_LBM, l7Cut1Ofs, l7Cut2Ofs, l7Cut3Ofs);
    GRAB_LANDSCAPE(STASH_L2_LBM, l2Cut1Ofs, l2Cut2Ofs, l2Cut3Ofs);
    GRAB_LANDSCAPE(STASH_L5_LBM, l5Cut1Ofs, l5Cut2Ofs, l5Cut3Ofs);
    GRAB_LANDSCAPE(STASH_L8_LBM, l8Cut1Ofs, l8Cut2Ofs, l8Cut3Ofs);
    GRAB_LANDSCAPE(STASH_L3_LBM, l3Cut1Ofs, l3Cut2Ofs, l3Cut3Ofs);
    GRAB_LANDSCAPE(STASH_L6_LBM, l6Cut1Ofs, l6Cut2Ofs, l6Cut3Ofs);
    GRAB_LANDSCAPE(STASH_L9_LBM, l9Cut1Ofs, l9Cut2Ofs, l9Cut3Ofs);
  } else {
    STUB_LANDSCAPE(l1Cut1Ofs, l1Cut2Ofs, l1Cut3Ofs);
    STUB_LANDSCAPE(l4Cut1Ofs, l4Cut2Ofs, l4Cut3Ofs);
    STUB_LANDSCAPE(l7Cut1Ofs, l7Cut2Ofs, l7Cut3Ofs);
    STUB_LANDSCAPE(l2Cut1Ofs, l2Cut2Ofs, l2Cut3Ofs);
    STUB_LANDSCAPE(l5Cut1Ofs, l5Cut2Ofs, l5Cut3Ofs);
    STUB_LANDSCAPE(l8Cut1Ofs, l8Cut2Ofs, l8Cut3Ofs);
    STUB_LANDSCAPE(l3Cut1Ofs, l3Cut2Ofs, l3Cut3Ofs);
    STUB_LANDSCAPE(l6Cut1Ofs, l6Cut2Ofs, l6Cut3Ofs);
    STUB_LANDSCAPE(l9Cut1Ofs, l9Cut2Ofs, l9Cut3Ofs);
  }

  stshInitAudioAssets(grab);
  stshLoadAudioDrivers(grab);
  stshInitSprites(grab);
  stshInitTxtFiles(grab);

  /* The animations. */
  if (grab) {
    STORED(sky06FliOfs) = stshStoreDosFile(StshNames[STASH_SKY06_FLI], 0);
  } else {
    STORED(sky06FliOfs) = stshAllocStub();
  }
  if (grab) {
    STORED(l9Cut4Ofs) = stshStoreDosFile("bolt12.fli", 0);
  } else {
    STORED(l9Cut4Ofs) = stshAllocStub();
  }

  /* The title, defeat and credits screens. */
  if (grab) {
    lbm = grabLbm(STASH_SSILOGO_LBM, 0, 0);
    STORED(ssilogoCut1Ofs) = STORE_PALETTE(lbm);
    STORED(ssilogoCut2Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0xc7);
    stgFreeTmp(lbm);
  } else {
    STORED(ssilogoCut1Ofs) = stshAllocStub();
    STORED(ssilogoCut2Ofs) = stshAllocStub();
  }
  if (grab) {
    lbm = grabLbm(STASH_YOULOSE1_LBM, 0, 0);
    STORED(youlose1Cut1Ofs) = STORE_PALETTE(lbm);
    STORED(youlose1Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0x90);
    stgFreeTmp(lbm);
  } else {
    STORED(youlose1Cut1Ofs) = stshAllocStub();
    STORED(youlose1Cut2Ofs) = stshAllocStub();
  }
  if (grab) {
    lbm = grabLbm(STASH_CRED01_LBM, 0, 0);
    STORED(cred01Cut1Ofs) = STORE_PALETTE(lbm);
    STORED(cred01Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0xc7);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_CRED02_LBM, 0, 0);
    STORED(cred02Cut1Ofs) = STORE_PALETTE(lbm);
    STORED(cred02Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0xc7);
    stgFreeTmp(lbm);
    lbm = grabLbm(STASH_CRED03_LBM, 0, 0);
    STORED(cred03Cut1Ofs) = STORE_PALETTE(lbm);
    STORED(cred03Cut2Ofs) = STORE_CUT(lbm, 0, 0, 0x13f, 0xc7);
    stgFreeTmp(lbm);
  } else {
    STORED(cred01Cut1Ofs) = stshAllocStub();
    STORED(cred01Cut2Ofs) = stshAllocStub();
    STORED(cred02Cut1Ofs) = stshAllocStub();
    STORED(cred02Cut2Ofs) = stshAllocStub();
    STORED(cred03Cut1Ofs) = stshAllocStub();
    STORED(cred03Cut2Ofs) = stshAllocStub();
  }

  /* The demo's saved game. */
  if (grab) {
    STORED(cred03Cut3Ofs) = stshStoreDosFile("save.999", 0);
  } else {
    STORED(cred03Cut3Ofs) = stshAllocStub();
  }
}


/* 81b9:3e84 */

/* Store the nine 100x65 cells of LBM `file_normal` (and of `file_ruin`) as the middle cuts of
   the building rows index..index+8: the bottom-left cell is row index+8, the top-right one row
   index. */
void grabBldMiddleCells(int16_t index, int16_t file_normal, int16_t file_ruin)
{
  stg_tmp_t far *lbm;

  lbm = grabLbmTR(file_normal);
  BLD_NORMAL[index + 8][1] = STORE_SPRITE(lbm, 0, 0x82, 0x63, 0xc2, 0x1a, -1);
  BLD_NORMAL[index + 7][1] = STORE_SPRITE(lbm, 0x64, 0x82, 0xc7, 0xc2, 0x1a, -1);
  BLD_NORMAL[index + 6][1] = STORE_SPRITE(lbm, 0xc8, 0x82, 0x12b, 0xc2, 0x1a, -1);
  BLD_NORMAL[index + 5][1] = STORE_SPRITE(lbm, 0, 0x41, 0x63, 0x81, 0x1a, -1);
  BLD_NORMAL[index + 4][1] = STORE_SPRITE(lbm, 0x64, 0x41, 0xc7, 0x81, 0x1a, -1);
  BLD_NORMAL[index + 3][1] = STORE_SPRITE(lbm, 0xc8, 0x41, 0x12b, 0x81, 0x1a, -1);
  BLD_NORMAL[index + 2][1] = STORE_SPRITE(lbm, 0, 0, 0x63, 0x40, 0x1a, -1);
  BLD_NORMAL[index + 1][1] = STORE_SPRITE(lbm, 0x64, 0, 0xc7, 0x40, 0x1a, -1);
  BLD_NORMAL[index][1] = STORE_SPRITE(lbm, 0xc8, 0, 0x12b, 0x40, 0x1a, -1);
  stgFreeTmp(lbm);
  lbm = grabLbmTR(file_ruin);
  BLD_RUIN[index + 8][1] = STORE_SPRITE(lbm, 0, 0x82, 0x63, 0xc2, 0x1a, -1);
  BLD_RUIN[index + 7][1] = STORE_SPRITE(lbm, 0x64, 0x82, 0xc7, 0xc2, 0x1a, -1);
  BLD_RUIN[index + 6][1] = STORE_SPRITE(lbm, 0xc8, 0x82, 0x12b, 0xc2, 0x1a, -1);
  BLD_RUIN[index + 5][1] = STORE_SPRITE(lbm, 0, 0x41, 0x63, 0x81, 0x1a, -1);
  BLD_RUIN[index + 4][1] = STORE_SPRITE(lbm, 0x64, 0x41, 0xc7, 0x81, 0x1a, -1);
  BLD_RUIN[index + 3][1] = STORE_SPRITE(lbm, 0xc8, 0x41, 0x12b, 0x81, 0x1a, -1);
  BLD_RUIN[index + 2][1] = STORE_SPRITE(lbm, 0, 0, 0x63, 0x40, 0x1a, -1);
  BLD_RUIN[index + 1][1] = STORE_SPRITE(lbm, 0x64, 0, 0xc7, 0x40, 0x1a, -1);
  BLD_RUIN[index][1] = STORE_SPRITE(lbm, 0xc8, 0, 0x12b, 0x40, 0x1a, -1);
  stgFreeTmp(lbm);
}


/* 81b9:43f1 */

/* The stubs of grabBldMiddleCells: the middle cuts of rows index+8..index, normal and ruin. */
void stshStubBldMiddleCells(int16_t index)
{
  BLD_NORMAL[index + 8][1] = stshAllocStub();
  BLD_NORMAL[index + 7][1] = stshAllocStub();
  BLD_NORMAL[index + 6][1] = stshAllocStub();
  BLD_NORMAL[index + 5][1] = stshAllocStub();
  BLD_NORMAL[index + 4][1] = stshAllocStub();
  BLD_NORMAL[index + 3][1] = stshAllocStub();
  BLD_NORMAL[index + 2][1] = stshAllocStub();
  BLD_NORMAL[index + 1][1] = stshAllocStub();
  BLD_NORMAL[index][1] = stshAllocStub();
  BLD_RUIN[index + 8][1] = stshAllocStub();
  BLD_RUIN[index + 7][1] = stshAllocStub();
  BLD_RUIN[index + 6][1] = stshAllocStub();
  BLD_RUIN[index + 5][1] = stshAllocStub();
  BLD_RUIN[index + 4][1] = stshAllocStub();
  BLD_RUIN[index + 3][1] = stshAllocStub();
  BLD_RUIN[index + 2][1] = stshAllocStub();
  BLD_RUIN[index + 1][1] = stshAllocStub();
  BLD_RUIN[index][1] = stshAllocStub();
}
