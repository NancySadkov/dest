/*
 * ovc10_constr.c - the construction view: the perspective map view and the close-up band view.
 * original: 36ce:0000 - 36ce:33e1 (20 functions)
 *
 * The map view (BlitRects[0]) shows nine rows of map cells receding from the cursor
 * (GfxRndSeed, GfxRndSeed2); row r of the view is map row GfxRndSeed2 - r and its squares are
 * mapSquare*[rowMapSquareFirst[r] .. rowMapSquareEnd[r]).  The band view (BlitRects[3]) shows
 * the three nearest rows larger, with the band arrays Square*.  Every square is drawn as two
 * shaded triangles between its four corners; buildings are drawn on top of their squares.
 *
 * Corner heights come from GMapCells relative to SmoothPrev, the base height of the view
 * around the cursor (constr_recomputeSmoothPrev), and are scaled by depth (bandShadeTable).
 */
#include "recovered.h"

#define MAP_W           148             /* map columns */
#define MAP_H           60              /* map rows */
#define MAPF_WATER      0x0003          /* map flag bits: (half of) the cell is flooded */
#define MAPF_DIAGONAL   0x0004          /* map flag bit: the cell is split along the other diagonal */

#define COL_WATER       0xE2            /* the colour of a flooded triangle */
#define VIEW_LEFT       12              /* x range of the map view in BlitRects[0] */
#define VIEW_RIGHT      222
#define BAND_LEFT       239             /* x range of the band view in BlitRects[3] */
#define BAND_RIGHT      308

/* The cursor position, compared signed throughout this module. */
#define CURSOR_X        ((int)GfxRndSeed)
#define CURSOR_Y        ((int)GfxRndSeed2)

/* Screen corners of the squares.  The far edge of a square runs from LeftX to RightX at the
   row's far y; the near edge from the arrays named TopY / BottomY (both really x) at the
   row's near y (ScreenOriginX / RowScreenX, really a y). */
#define MAP_FAR_LX(sq)  ((int)mapSquareLeftX[sq])
#define MAP_FAR_RX(sq)  ((int)mapSquareRightX[sq])
#define MAP_NEAR_LX(sq) ((int)mapSquareTopY[sq])
#define MAP_NEAR_RX(sq) ((int)mapSquareBottomY[sq])
#define MAP_FAR_Y(row)  ((int)ScreenOriginY[row])
#define MAP_NEAR_Y(row) ((int)ScreenOriginX[row])

#define BAND_FAR_LX(sq)  ((int)SquareLeftX[sq])
#define BAND_FAR_RX(sq)  ((int)SquareRightX[sq])
#define BAND_NEAR_LX(sq) ((int)SquareTopY[sq])
#define BAND_NEAR_RX(sq) ((int)SquareBottomY[sq])
#define BAND_FAR_Y(row)  ((int)RowScreenY[row])
#define BAND_NEAR_Y(row) ((int)RowScreenX[row])

/* Building graphics, [bldType][side] (side 0..2; the season for seasonal buildings). */
#define BLD_GFX         ((void far * (far *)[3])BldGfxNormal)
#define BLD_RUIN        ((void far * (far *)[3])BldGfxRuin)

/* The landscape backdrop: a left and a right cut per season (l1Cut1/l1Cut3, l4Cut1/l4Cut3,
   ... eight bytes apart), indexed by seasonGroupBase + GSeason. */
typedef struct {
  void far *left;
  void far *right;
} landcuts_t;
#define LAND_CUTS       ((landcuts_t far *)&l1Cut1Ofs)

/* The per-x tables of the front map row, filled by constr_drawPieceIcons.  They are the two
   211-word tables in front of columnScreenY in segment 16b3 (16b3:0000 and 16b3:01a6), which
   the recovered data does not define on their own. */
#define COLUMN(x)       ((x) - (unsigned)VIEW_LEFT)     /* index of screen x in the tables */
#define columnWalkable  (((int far *)columnScreenY) - 2 * 211)
#define columnSlope     (((int far *)columnScreenY) - 211)

#define SET_GAME_STATE(state) \
  { GGameState = (state); if (DebugVerbose) printf("%d \r", GGameState); }


/* 36ce:0000 */

/* The height of the map cell at column offset `col` and view row `row` from the cursor, or 0
   outside the map. */
int constr_getCellAtOffset(int col, int row)
{
  if (col + CURSOR_X >= MAP_W || col + CURSOR_X < 0 ||
      CURSOR_Y - row >= MAP_H || CURSOR_Y - row < 0) {
    return 0;
  }
  return GMapCells[CURSOR_Y - row][col + CURSOR_X];
}


/* 36ce:0080 */

/* The low byte of the map flags at (col, row) from the cursor, or MAPF_WATER outside the map. */
unsigned char constr_getFlagsAtOffset(int col, int row)
{
  if (col + CURSOR_X >= MAP_W || col + CURSOR_X < 0 ||
      CURSOR_Y - row >= MAP_H || CURSOR_Y - row < 0) {
    return MAPF_WATER;
  }
  return GMapFlags[CURSOR_Y - row][col + CURSOR_X];
}


/* 36ce:0101 */

/* Store the cell height at (col, row) in *cell and return the corner's screen height: three
   pixels per step above SmoothPrev, scaled for the depth of view row `row`. */
int constr_sampleCorner(int col, int row, int far *cell)
{
  int height;

  *cell = constr_getCellAtOffset(col, row);
  height = *cell - (int)SmoothPrev;
  height = height * 3;
  return height >= 0 ? height * bandShadeTable[row + 1] >> 4
                     : height * bandShadeTable[row + 1] / 16;
}


/* 36ce:0159 */

/* The building type of the unit at (col, row) from the cursor (0 outside the map); stores
   its level in HighlightLevel. */
int constr_setHighlightAtOffset(int col, int row)
{
  if (col + CURSOR_X >= MAP_W || col + CURSOR_X < 0 ||
      CURSOR_Y - row >= MAP_H || CURSOR_Y - row < 0) {
    return 0;
  }
  HighlightLevel = GUnits[GUnitGrid[col + CURSOR_X][CURSOR_Y - row]].level;
  return GUnits[GUnitGrid[col + CURSOR_X][CURSOR_Y - row]].bldType;
}


/* 36ce:023c */

/* Set SmoothPrev, the base height of the view, from the cells around the cursor: the lowest
   of five, but at most 90 pixels below the highest of three. */
void constr_recomputeSmoothPrev(void)
{
  int highest;
  int cell;
  int lowest;
  int height;

  SmoothPrev = 0;
  lowest = constr_sampleCorner(-1, -1, &cell);
  highest = lowest;
  height = constr_sampleCorner(0, -1, &cell);
  if (height < lowest) {
    lowest = height;
  }
  if (height > highest) {
    highest = height;
  }
  height = constr_sampleCorner(1, -1, &cell);
  if (height < lowest) {
    lowest = height;
  }
  if (height > highest) {
    highest = height;
  }
  height = constr_sampleCorner(2, -1, &cell);
  if (height < lowest) {
    lowest = height;
  }
  height = constr_sampleCorner(-2, -1, &cell);
  if (height < lowest) {
    lowest = height;
  }
  if (highest - lowest > 90) {
    lowest = highest - 90;
  }
  SmoothPrev = lowest / 3;
}


/* 36ce:02f0 */

void constr_redrawMap(void)
{
  if (GOngoingBattle) {
    ovc13_drawTerrainPanel();
  } else {
    ovc13_drawCells();
  }
  attact_drawAverageBar();
}


/* 36ce:0313 */

/* Copy the staged rectangle `br` (its seg holds the staging buffer) to the screen. */
void blitRect(brect_t far *br)
{
  blitRaw(br->x, br->y, br->w, br->h, br->seg, 0xA000);
}


/* 36ce:0345 */

/* Copy the screen area of `rect` into its staging buffer, hiding the mouse meanwhile. */
void constr_blitRawToScreen(brect_t far *rect)
{
  unsigned stageSeg;

  stageSeg = rect->seg;
  rect->seg = 0xA000;
  miceRestoreArea(rect);
  blitRaw(rect->x, rect->y, rect->w, rect->h, 0xA000, stageSeg);
  miceBlitRect(rect);
  rect->seg = stageSeg;
}


/* 36ce:03a6 */

/* Redraw the terrain panel (in battle) and the map overview through a staging buffer. */
void constr_redrawBattleView(void)
{
  void far *buf;
  unsigned stageSeg;

  buf = stshAlloc(64015L);
  stageSeg = FP_SEG(alignToSeg(buf));
  if (GOngoingBattle) {
    BlitRects[0].seg = stageSeg;
    miceRestoreArea(&BlitRects[0]);
    ovc13_drawTerrainPanel();
    miceBlitRect(&BlitRects[0]);
    blitRect(&BlitRects[0]);
    miceUpdate();
    BlitRects[0].seg = 0xA000;
  }
  if (!GOngoingBattle || !draw_textArena()) {
    BlitRects[3].seg = stageSeg;
    miceRestoreArea(&BlitRects[3]);
    ovc13_drawCells();
    miceBlitRect(&BlitRects[3]);
    blitRect(&BlitRects[3]);
    miceUpdate();
    BlitRects[3].seg = 0xA000;
  }
  stshFree(buf);
  attact_drawAverageBar();
}


/* 36ce:049f */

/* The colour of a terrain triangle with corner heights a, b, c, shaded by its slope;
   COL_WATER if its half of the cell (`half` of `flags`) is flooded. */
unsigned char constr_compute1(unsigned char a, unsigned char b, unsigned char c,
                              unsigned char flags, unsigned char half)
{
  return (flags & half) ? COL_WATER : driver_compute1(a, b, c);
}


/* 36ce:04c4 */

/* As constr_compute1, without the slope term (for the front faces). */
unsigned char constr_compute2(unsigned char a, unsigned char b, unsigned char c,
                              unsigned char flags, unsigned char half)
{
  return (flags & half) ? COL_WATER : driver_compute2(a, b, c);
}


/* 36ce:04e9 */

/* Draw the front faces of the nearest map row (row 0) down to the bottom of the view, the
   placement outline along their top edge, and the fences/walls (building flag 2) of the row. */
void constr_drawSquare(brect_t far *clip)
{
  int bldType;
  int frontL;
  int frontR;
  int cellL;
  int cellR;
  int heightL;
  int heightR;
  int colourA;
  int colourB;
  unsigned char flags;
  int sq;
  int col;

  for (sq = rowMapSquareFirst[0]; sq < (int)rowMapSquareEnd[0]; sq++) {
    if (MAP_FAR_RX(sq) < VIEW_LEFT || MAP_FAR_LX(sq) > VIEW_RIGHT) {
      continue;
    }
    col = mapSquareColumn[sq];
    frontL = constr_getCellAtOffset(col, -2);
    frontR = constr_getCellAtOffset(col + 1, -2);
    heightL = constr_sampleCorner(col, -1, &cellL);
    heightR = constr_sampleCorner(col + 1, -1, &cellR);
    flags = constr_getFlagsAtOffset(col, -1);
    if (flags & MAPF_DIAGONAL) {
      colourA = constr_compute2(cellL, cellR, frontL, flags, 1);
      ovc07_fillTriangle(MAP_FAR_LX(sq), MAP_FAR_Y(0) - heightL, MAP_FAR_RX(sq),
                         MAP_FAR_Y(0) - heightR, MAP_FAR_LX(sq), 150, colourA, clip);
      colourB = constr_compute2(frontL, frontR, cellR, flags, 2);
      ovc07_fillTriangle(MAP_FAR_RX(sq), MAP_FAR_Y(0) - heightR, MAP_FAR_LX(sq), 150,
                         MAP_FAR_RX(sq), 150, colourB, clip);
    } else {
      colourA = constr_compute2(cellL, cellR, frontR, flags, 2);
      ovc07_fillTriangle(MAP_FAR_LX(sq), MAP_FAR_Y(0) - heightL, MAP_FAR_RX(sq),
                         MAP_FAR_Y(0) - heightR, MAP_FAR_RX(sq), 150, colourA, clip);
      colourB = constr_compute2(frontL, frontR, cellL, flags, 1);
      ovc07_fillTriangle(MAP_FAR_LX(sq), MAP_FAR_Y(0) - heightL, MAP_FAR_LX(sq), 150,
                         MAP_FAR_RX(sq), 150, colourB, clip);
    }
    if (constr_checkPlacement(col + CURSOR_X, CURSOR_Y)) {
      ovc07_clipAndDrawLine(MAP_FAR_LX(sq), MAP_FAR_Y(0) - heightL, MAP_FAR_RX(sq),
                            MAP_FAR_Y(0) - heightR, colourA - 2, clip);
      ovc07_clipAndDrawLine(MAP_FAR_LX(sq), MAP_FAR_Y(0) - heightL + 1, MAP_FAR_RX(sq),
                            MAP_FAR_Y(0) - heightR + 1, colourA - 1, clip);
    }
  }
  for (sq = rowMapSquareFirst[0]; sq < (int)rowMapSquareEnd[0]; sq++) {
    col = mapSquareColumn[sq];
    bldType = constr_setHighlightAtOffset(col, 0);
    if (bldType == 0) {
      continue;
    }
    heightL = constr_sampleCorner(col, -1, &cellL);
    if (BuildingTypes[bldType].flags & 2) {
      blit_gradientV(BLD_GFX[bldType][1], MAP_FAR_LX(sq), bandOrigin[0] - heightL, 16, 99, 16,
                     clip);
      ovc15_fillGridColumn(mapSquareLeftX[sq] - VIEW_LEFT);
    }
  }
}


/* 36ce:08ee */

/* Blit the front-row objects (building flags 1 or 4) of the nearest map row into `rect`. */
void constr_blitRowObjects(brect_t far *rect)
{
  int bldType;
  int sq;
  int col;

  for (sq = rowMapSquareFirst[0]; sq < (int)rowMapSquareEnd[0]; sq++) {
    col = mapSquareColumn[sq];
    if (col + 47 < VIEW_LEFT || col > VIEW_RIGHT) {
      continue;
    }
    bldType = constr_setHighlightAtOffset(col, 0);
    if (BuildingTypes[bldType].flags & 5) {
      blitGfxRect(BLD_GFX[bldType][2], MAP_FAR_LX(sq), 144, rect, 16, 0);
    }
  }
}


/* 36ce:0995 */

/* Draw the map view into BlitRects[0] (the band view and terrain panel in battle): the
   landscape backdrop, the terrain of the nine rows from back to front with their buildings,
   the front faces of row 0, the per-x tables of the front row and the cursor position. */
void constr_drawPieceIcons(void)
{
  unsigned savedSeg;
  int step;
  int total;
  int blocked;
  unsigned char flags;
  int bldType;
  int bias;
  unsigned scroll;
  unsigned char shades[6] = { 0x10, 0x0C, 0x06, 0x04, 0x02, 0x01 };
  int heightL;
  int heightR;
  int heightTL;
  int heightTR;
  int heightBL;
  int heightBR;
  int cellTL;
  int cellTR;
  int cellBL;
  int cellBR;
  int col;
  int lowest;
  int colour;
  int x;
  int topY;
  int slope;
  int width;
  unsigned char pass;
  char text[80];
  int sq;
  int row;

  if (GOngoingBattle) {
    constr_drawTiles();
    ovc13_drawTerrainPanel();
    attact_drawAverageBar();
    return;
  }
  ovc13_drawCells();
  constr_recomputeSmoothPrev();
  bldrec_updateCursorColumns();
  SET_GAME_STATE(0x24);

  /* the landscape backdrop, scrolled with the cursor, and the sky band */
  scroll = CURSOR_X >> 2;
  if (VIEW_LEFT - scroll + 319 >= VIEW_LEFT) {
    blitGfxRect(LAND_CUTS[seasonGroupBase + GSeason].left, VIEW_LEFT - scroll, 7, &BlitRects[0],
                16, 0);
  }
  if (VIEW_LEFT - scroll + 320 <= VIEW_RIGHT) {
    blitGfxRect(LAND_CUTS[seasonGroupBase + GSeason].right, VIEW_LEFT - scroll + 320, 7,
                &BlitRects[0], 16, 0);
  }
  driver_fillRect(VIEW_LEFT, 0x43, VIEW_RIGHT, 0x56, 0xF0, BlitRects[0].seg);
  SET_GAME_STATE(0x53);

#define PT_TL  MAP_FAR_LX(sq), MAP_FAR_Y(row) - heightTL
#define PT_TR  MAP_FAR_RX(sq), MAP_FAR_Y(row) - heightTR
#define PT_BL  MAP_NEAR_LX(sq), MAP_NEAR_Y(row) - heightBL
#define PT_BR  MAP_NEAR_RX(sq), MAP_NEAR_Y(row) - heightBR
  for (row = 8; row >= 0; row--) {
    /* the terrain: two triangles per square, split along the cell's diagonal */
    for (sq = rowMapSquareFirst[row]; sq < (int)rowMapSquareEnd[row]; sq++) {
      col = mapSquareColumn[sq];
      heightTL = constr_sampleCorner(col, row - 1, &cellTL);
      heightTR = constr_sampleCorner(col + 1, row - 1, &cellTR);
      heightBL = constr_sampleCorner(col, row, &cellBL);
      heightBR = constr_sampleCorner(col + 1, row, &cellBR);
      flags = constr_getFlagsAtOffset(col, row);
      if (!(flags & MAPF_DIAGONAL)) {
        if (col < 0) {
          colour = constr_compute1(cellTL, cellTR, cellBL, flags, 1);
          ovc07_fillTriangle(PT_BL, PT_TL, PT_TR, colour, &BlitRects[0]);
          colour = constr_compute1(cellBL, cellBR, cellTR, flags, 2);
          ovc07_fillTriangle(PT_BL, PT_BR, PT_TR, colour, &BlitRects[0]);
        } else {
          colour = constr_compute1(cellBL, cellBR, cellTR, flags, 2);
          ovc07_fillTriangle(PT_BL, PT_BR, PT_TR, colour, &BlitRects[0]);
          colour = constr_compute1(cellTL, cellTR, cellBL, flags, 1);
          ovc07_fillTriangle(PT_BL, PT_TL, PT_TR, colour, &BlitRects[0]);
        }
      } else {
        if (col < 0) {
          colour = constr_compute1(cellBL, cellBR, cellTL, flags, 1);
          ovc07_fillTriangle(PT_BL, PT_BR, PT_TL, colour, &BlitRects[0]);
          colour = constr_compute1(cellTL, cellTR, cellBR, flags, 2);
          ovc07_fillTriangle(PT_BR, PT_TL, PT_TR, colour, &BlitRects[0]);
        } else {
          colour = constr_compute1(cellTL, cellTR, cellBR, flags, 2);
          ovc07_fillTriangle(PT_BR, PT_TL, PT_TR, colour, &BlitRects[0]);
          colour = constr_compute1(cellBL, cellBR, cellTL, flags, 1);
          ovc07_fillTriangle(PT_BL, PT_BR, PT_TL, colour, &BlitRects[0]);
        }
      }
    }
    if (row > 5) {
      continue;
    }
    /* the buildings: those with flags2 bit 0x800 in the first pass, the others in the second */
    for (pass = 0; pass <= 1; pass++) {
      for (sq = rowMapSquareFirst[row]; sq < (int)rowMapSquareEnd[row]; sq++) {
        col = mapSquareColumn[sq];
        bldType = constr_setHighlightAtOffset(col, row);
        SET_GAME_STATE(0x37);
        if (bldType >= 248) {
          printf("Bad House # %d \r", bldType);
          biosReadKey();
          continue;
        }
        if (bldType == 0) {
          continue;
        }
        if (!((!pass && (BuildingTypes[bldType].flags2 & 0x800)) ||
              (pass && !(BuildingTypes[bldType].flags2 & 0x800)))) {
          continue;
        }
        if (BuildingTypes[bldType].size <= 1) {
          heightTL = constr_sampleCorner(col, row - 1, &cellTL);
          heightBL = constr_sampleCorner(col, row, &cellBL);
          heightTR = constr_sampleCorner(col + 1, row - 1, &cellTR);
          heightBR = constr_sampleCorner(col + 1, row, &cellBR);
        } else if (BuildingTypes[bldType].size <= 2) {
          heightTL = constr_sampleCorner(col, row - 1, &cellTL);
          heightBL = constr_sampleCorner(col, row, &cellBL);
          heightTR = constr_sampleCorner(col + 2, row - 1, &cellTR);
          heightBR = constr_sampleCorner(col + 2, row, &cellBR);
        } else {
          heightTL = constr_sampleCorner(col + 1, row - 1, &cellTL);
          heightBL = constr_sampleCorner(col + 1, row, &cellBL);
          heightTR = constr_sampleCorner(col + 2, row - 1, &cellTR);
          heightBR = constr_sampleCorner(col + 2, row, &cellBR);
        }
        /* ground level: the mean corner height, but no lower than the lower back corner
           minus cornerShadeBias */
        bias = cornerShadeBias[row];
        lowest = heightBL + heightTL + heightTR + heightBR >> 2;
        if ((heightTL - bias < heightTR - bias ? heightTL - bias : heightTR - bias) > lowest) {
          lowest = heightTL - bias < heightTR - bias ? heightTL - bias : heightTR - bias;
        }
        if (!BuildingTypes[bldType].flags) {
          /* an ordinary building sprite */
          if (BuildingTypes[bldType].flags2 & 0x20) {
            blitGfxRect(BLD_GFX[bldType][GSeason], MAP_FAR_LX(sq), bandOrigin[row] - lowest,
                        &BlitRects[0], shades[row], 0);
          } else if (BLD_RUIN[bldType][mapSquareSide[sq]] && row <= 2 && HighlightLevel < 8) {
            /* a damaged building: the ruin, with the intact sprite dithered over it */
            blitGfxRect(BLD_RUIN[bldType][mapSquareSide[sq]], MAP_FAR_LX(sq),
                        bandOrigin[row] - lowest, &BlitRects[0], shades[row], 0);
            if (HighlightLevel > 1) {
              gfxRlePrepare(BLD_GFX[bldType][mapSquareSide[sq]], MAP_FAR_LX(sq),
                            bandOrigin[row] - lowest, &BlitRects[0], shades[row], 0, 0,
                            HighlightLevel * 255 / 8, 0);
            }
          } else {
            blitGfxRect(BLD_GFX[bldType][mapSquareSide[sq]], MAP_FAR_LX(sq),
                        bandOrigin[row] - lowest, &BlitRects[0], shades[row], 0);
          }
          continue;
        }
        /* walls and fences, drawn as textured faces along the square's edges */
        if (BuildingTypes[bldType].flags & 0x10) {
          for (step = 0; step < 6; step++) {
            blit_gradientBand(BLD_GFX[bldType][1], BLD_RUIN[bldType][1],
                              MAP_FAR_LX(sq) * (5 - step) / 5 + MAP_FAR_RX(sq) * step / 5,
                              (bandOrigin[row] - heightTL) * (5 - step) / 5 +
                                  (bandOrigin[row] - heightTR) * step / 5,
                              shades[row],
                              MAP_NEAR_LX(sq) * (5 - step) / 5 + MAP_NEAR_RX(sq) * step / 5,
                              (bandOrigin[row + 1] - heightBL) * (5 - step) / 5 +
                                  (bandOrigin[row + 1] - heightBR) * step / 5,
                              shades[row + 1], &BlitRects[0], HighlightLevel);
          }
        }
        if (BuildingTypes[bldType].flags & 0x0A) {
          if (MAP_FAR_LX(sq) == MAP_NEAR_LX(sq)) {
            blit_gradientV(BLD_GFX[bldType][1], MAP_FAR_LX(sq), bandOrigin[row] - heightTL,
                           shades[row], bandOrigin[row + 1] - heightBL, shades[row + 1],
                           &BlitRects[0]);
          } else {
            blit_gradientLine(BLD_GFX[bldType][0], PT_TL, shades[row], PT_BL, shades[row + 1],
                              &BlitRects[0], 0);
          }
        }
        if (BuildingTypes[bldType].flags & 0x08) {
          if (MAP_NEAR_RX(sq) == MAP_FAR_RX(sq)) {
            blit_gradientV(BLD_GFX[bldType][1], MAP_FAR_RX(sq), bandOrigin[row] - heightTR,
                           shades[row], bandOrigin[row + 1] - heightBR, shades[row + 1],
                           &BlitRects[0]);
          } else {
            blit_gradientLine(BLD_GFX[bldType][0], PT_TR, shades[row], PT_BR, shades[row + 1],
                              &BlitRects[0], 0);
          }
        }
        if ((BuildingTypes[bldType].flags & 0x04) ||
            ((BuildingTypes[bldType].flags & 0x01) && row != 0)) {
          blit_gradientLine(BLD_GFX[bldType][0], PT_TL, shades[row], PT_TR, shades[row],
                            &BlitRects[0], 0);
        }
      }
    }
  }
#undef PT_TL
#undef PT_TR
#undef PT_BL
#undef PT_BR
  SET_GAME_STATE(0x25);
  constr_drawSquare(&BlitRects[0]);

  /* the screen y, slope and walkability of every x column of the front row */
  total = 0;
  blocked = 0;
  for (sq = rowMapSquareFirst[0]; sq < (int)rowMapSquareEnd[0]; sq++) {
    if (MAP_FAR_RX(sq) < VIEW_LEFT || MAP_FAR_LX(sq) > VIEW_RIGHT) {
      continue;
    }
    col = mapSquareColumn[sq];
    heightL = constr_sampleCorner(col, -1, &cellBL);
    heightR = constr_sampleCorner(col + 1, -1, &cellBR);
    flags = constr_getFlagsAtOffset(col, -1);
    topY = MAP_FAR_Y(0) - heightL;
    slope = (MAP_FAR_Y(0) - heightR) - (MAP_FAR_Y(0) - heightL);
    width = MAP_FAR_RX(sq) - MAP_FAR_LX(sq);
    for (x = MAP_FAR_LX(sq); x <= MAP_FAR_RX(sq); x++) {
      if (x < VIEW_LEFT || x > VIEW_RIGHT) {
        continue;
      }
      columnScreenY[COLUMN(x)] = topY + slope * (x - MAP_FAR_LX(sq)) / width;
      columnSlope[COLUMN(x)] = -slope;
      if (flags & MAPF_WATER) {
        columnWalkable[COLUMN(x)] = 0;
        if (flags & MAPF_WATER) {
          blocked++;
        }
        total++;
      } else {
        columnWalkable[COLUMN(x)] = 1;
      }
    }
  }
  if (AgntClearFlag) {
    agnt_clear();
    AgntClearFlag = 0;
  }
  GAnimPlaying = 1;
  SET_GAME_STATE(0x26);

  /* the cursor position */
  savedSeg = TextBlitDstSeg;
  TextBlitDstSeg = BlitRects[0].seg;
  TextBlitX = 0xB6;
  TextBlitY = 10;
  if (!GameRunning) {
    blitText(stsprintf(text, "(%d, %d)", alignUp4(GfxRndSeed), GfxRndSeed2),
             *(font_t far * far *)&Font02, 0x13F, 0xE0);
  }
  TextBlitDstSeg = savedSeg;
  agnt_freeAudioCuts();
  GGameState = 0x27;
  if (DebugVerbose) {
    printf("x:%d y:%d  %x %x %x %x   %x %x %x %x    \r", GfxRndSeed, GfxRndSeed2,
           (unsigned)GMapFlags[CURSOR_Y][CURSOR_X - 2] >> 4 & 0xF,
           (unsigned)GMapFlags[CURSOR_Y][CURSOR_X - 1] >> 4 & 0xF,
           (unsigned)GMapFlags[CURSOR_Y][CURSOR_X] >> 4 & 0xF,
           (unsigned)GMapFlags[CURSOR_Y][CURSOR_X + 1] >> 4 & 0xF,
           GMapFlags[CURSOR_Y + 1][CURSOR_X - 2] & MAPF_WATER,
           GMapFlags[CURSOR_Y + 1][CURSOR_X - 1] & MAPF_WATER,
           GMapFlags[CURSOR_Y + 1][CURSOR_X] & MAPF_WATER,
           GMapFlags[CURSOR_Y + 1][CURSOR_X + 1] & MAPF_WATER);
  }
  attact_drawAverageBar();
}


/* 36ce:1db4 */

/* Redraw the map view through a staging buffer and copy it and the band view to the screen. */
void constr_flushDirtyRects(void)
{
  void far *buf;
  unsigned stageSeg;

  buf = stshAlloc(64015L);
  stageSeg = FP_SEG(alignToSeg(buf));
  BlitRects[0].seg = stageSeg;
  BlitRects[3].seg = stageSeg;
  miceRestoreArea(&BlitRects[0]);
  miceRestoreArea(&BlitRects[3]);
  constr_drawPieceIcons();
  miceBlitRect(&BlitRects[0]);
  blitRect(&BlitRects[0]);
  miceUpdate();
  miceBlitRect(&BlitRects[3]);
  blitRect(&BlitRects[3]);
  BlitRects[3].seg = 0xA000;
  BlitRects[0].seg = 0xA000;
  stshFree(buf);
}


/* 36ce:1e76 */

/* Redraw the band view through a staging buffer. */
void constr_redrawTiles(void)
{
  void far *buf;
  unsigned stageSeg;

  buf = stshAlloc(64015L);
  stageSeg = FP_SEG(alignToSeg(buf));
  BlitRects[3].seg = stageSeg;
  miceRestoreArea(&BlitRects[3]);
  constr_drawTiles();
  miceBlitRect(&BlitRects[3]);
  blitRect(&BlitRects[3]);
  miceUpdate();
  BlitRects[3].seg = 0xA000;
  stshFree(buf);
}


/* 36ce:1efc */

/* Draw the whole construction screen (map and band view) through a staging buffer. */
void constr_drawBuildScreen(void)
{
  void far *buf;
  unsigned stageSeg;

  buf = stshAlloc(64015L);
  stageSeg = FP_SEG(alignToSeg(buf));
  BlitRects[0].seg = stageSeg;
  BlitRects[3].seg = stageSeg;
  GGameState = 0x22;
  constr_drawPieceIcons();
  GGameState = 0x23;
  blitRect(&BlitRects[0]);
  blitRect(&BlitRects[3]);
  BlitRects[3].seg = 0xA000;
  BlitRects[0].seg = 0xA000;
  stshFree(buf);
}


/* 36ce:1f99 */

/* Draw the band view (the three nearest rows, close up) into BlitRects[3]; while an arena
   text is up, the map overview instead. */
void constr_drawTiles(void)
{
  int bias;
  int scroll;
  unsigned char shades[6] = { 0x10, 0x0C, 0x06, 0x04, 0x02, 0x01 };
  int bldType;
  int heightL;
  int heightR;
  int heightTL;
  int heightTR;
  int heightBL;
  int heightBR;
  int cellTL;
  int cellTR;
  int cellBL;
  int cellBR;
  int col;
  int lowest;
  int topColour;
  int colour;
  unsigned char flags;
  int sq;
  int row;

  if (!draw_textArena()) {
    ovc13_drawCells();
    return;
  }
  scroll = CURSOR_X * 6 >> 6;
  if (BAND_LEFT - scroll + 119 >= BAND_LEFT) {
    blitGfxRect(LAND_CUTS[seasonGroupBase + GSeason].left, BAND_LEFT - scroll, 7, &BlitRects[3],
                6, 0);
  }
  if (BAND_LEFT - scroll + 120 <= BAND_RIGHT) {
    blitGfxRect(LAND_CUTS[seasonGroupBase + GSeason].right, BAND_LEFT - scroll + 320, 7,
                &BlitRects[3], 6, 0);
  }
  driver_fillRect(BAND_LEFT, 0x1D, BAND_RIGHT, 0x24, 0xF0, BlitRects[3].seg);
  constr_recomputeSmoothPrev();

#define PT_TL  BAND_FAR_LX(sq), BAND_FAR_Y(row) - heightTL
#define PT_TR  BAND_FAR_RX(sq), BAND_FAR_Y(row) - heightTR
#define PT_BL  BAND_NEAR_LX(sq), BAND_NEAR_Y(row) - heightBL
#define PT_BR  BAND_NEAR_RX(sq), BAND_NEAR_Y(row) - heightBR
  for (row = 2; row >= 0; row--) {
    for (sq = rowBandSquareFirst[row]; sq < (int)rowBandSquareEnd[row]; sq++) {
      col = squareColumn[sq];
      heightTL = constr_sampleCorner(col, row - 1, &cellTL) / 3;
      heightTR = constr_sampleCorner(col + 1, row - 1, &cellTR) / 3;
      heightBL = constr_sampleCorner(col, row, &cellBL) / 3;
      heightBR = constr_sampleCorner(col + 1, row, &cellBR) / 3;
      flags = constr_getFlagsAtOffset(col, row);
      if (!(flags & MAPF_DIAGONAL)) {
        if (col < 0) {
          colour = constr_compute1(cellTL, cellTR, cellBL, flags, 1);
          ovc07_fillTriangle(PT_BL, PT_TL, PT_TR, colour, &BlitRects[3]);
          colour = constr_compute1(cellBL, cellBR, cellTR, flags, 2);
          ovc07_fillTriangle(PT_BL, PT_BR, PT_TR, colour, &BlitRects[3]);
        } else {
          colour = constr_compute1(cellBL, cellBR, cellTR, flags, 2);
          ovc07_fillTriangle(PT_BL, PT_BR, PT_TR, colour, &BlitRects[3]);
          colour = constr_compute1(cellTL, cellTR, cellBL, flags, 1);
          ovc07_fillTriangle(PT_BL, PT_TL, PT_TR, colour, &BlitRects[3]);
        }
      } else {
        if (col < 0) {
          colour = constr_compute1(cellBL, cellBR, cellTL, flags, 1);
          ovc07_fillTriangle(PT_BL, PT_BR, PT_TL, colour, &BlitRects[3]);
          colour = constr_compute1(cellTL, cellTR, cellBR, flags, 2);
          ovc07_fillTriangle(PT_BR, PT_TL, PT_TR, colour, &BlitRects[3]);
        } else {
          colour = constr_compute1(cellTL, cellTR, cellBR, flags, 2);
          ovc07_fillTriangle(PT_BR, PT_TL, PT_TR, colour, &BlitRects[3]);
          colour = constr_compute1(cellBL, cellBR, cellTL, flags, 1);
          ovc07_fillTriangle(PT_BL, PT_BR, PT_TL, colour, &BlitRects[3]);
        }
      }
    }
    for (sq = rowBandSquareFirst[row]; sq < (int)rowBandSquareEnd[row]; sq++) {
      col = squareColumn[sq];
      bldType = constr_setHighlightAtOffset(col, row);
      if (bldType == 0) {
        continue;
      }
      heightTL = constr_sampleCorner(col, row - 1, &cellTL) / 3;
      heightBL = constr_sampleCorner(col, row, &cellBL) / 3;
      if (BuildingTypes[bldType].size <= 1) {
        heightTR = constr_sampleCorner(col + 1, row - 1, &cellTR) / 3;
        heightBR = constr_sampleCorner(col + 1, row, &cellBR) / 3;
      } else if (BuildingTypes[bldType].size <= 2) {
        heightTR = constr_sampleCorner(col + 2, row - 1, &cellTR) / 3;
        heightBR = constr_sampleCorner(col + 2, row, &cellBR) / 3;
      } else {
        heightTR = constr_sampleCorner(col + 4, row - 1, &cellTR) / 3;
        heightBR = constr_sampleCorner(col + 4, row, &cellBR) / 3;
      }
      lowest = heightBL + heightTL + heightTR + heightBR >> 2;
      bias = cornerShadeBias[row + 2];
      if ((heightTL - bias < heightTR - bias ? heightTL - bias : heightTR - bias) > lowest) {
        lowest = heightTL - bias < heightTR - bias ? heightTL - bias : heightTR - bias;
      }
      if (!BuildingTypes[bldType].flags) {
        if (BuildingTypes[bldType].flags2 & 0x20) {
          blitGfxRect(BLD_GFX[bldType][GSeason], BAND_FAR_LX(sq), rowBandOrigin[row] - lowest,
                      &BlitRects[3], shades[row + 2], 0);
        } else if (BLD_RUIN[bldType][squareSide[sq]] && row <= 1 && HighlightLevel <= 7) {
          blitGfxRect(BLD_RUIN[bldType][squareSide[sq]], BAND_FAR_LX(sq),
                      rowBandOrigin[row] - lowest, &BlitRects[3], shades[row + 2], 0);
          if (HighlightLevel > 1) {
            gfxRlePrepare(BLD_GFX[bldType][squareSide[sq]], BAND_FAR_LX(sq),
                          rowBandOrigin[row] - lowest, &BlitRects[3], shades[row + 2], 0, 0,
                          HighlightLevel * 255 / 8, 0);
          }
        } else {
          blitGfxRect(BLD_GFX[bldType][squareSide[sq]], BAND_FAR_LX(sq),
                      rowBandOrigin[row] - lowest, &BlitRects[3], shades[row + 2], 0);
        }
        continue;
      }
      if (BuildingTypes[bldType].flags & 0x0A) {
        if (BAND_FAR_LX(sq) == BAND_NEAR_LX(sq)) {
          blit_gradientV(BLD_GFX[bldType][1], BAND_FAR_LX(sq), rowBandOrigin[row] - heightTL,
                         shades[row + 2], rowBandOrigin[row + 1] - heightBL, shades[row + 3],
                         &BlitRects[3]);
        } else {
          blit_gradientLine(BLD_GFX[bldType][0], PT_TL, shades[row + 2], PT_BL, shades[row + 3],
                            &BlitRects[3], 0);
        }
      }
      if (BuildingTypes[bldType].flags & 0x08) {
        if (BAND_NEAR_RX(sq) == BAND_FAR_RX(sq)) {
          blit_gradientV(BLD_GFX[bldType][1], BAND_FAR_RX(sq), rowBandOrigin[row] - heightTR,
                         shades[row + 2], rowBandOrigin[row + 1] - heightBR, shades[row + 3],
                         &BlitRects[3]);
        } else {
          blit_gradientLine(BLD_GFX[bldType][0], PT_TR, shades[row + 2], PT_BR, shades[row + 3],
                            &BlitRects[3], 0);
        }
      }
      if ((BuildingTypes[bldType].flags & 0x04) ||
          ((BuildingTypes[bldType].flags & 0x01) && row != 0)) {
        blit_gradientLine(BLD_GFX[bldType][0], PT_TL, shades[row + 2], PT_TR, shades[row + 2],
                          &BlitRects[3], 0);
      }
    }
  }
#undef PT_TL
#undef PT_TR
#undef PT_BL
#undef PT_BR

  /* the front faces of the nearest row */
  for (sq = rowBandSquareFirst[0]; sq < (int)rowBandSquareEnd[0]; sq++) {
    if (BAND_FAR_RX(sq) < BAND_LEFT || BAND_FAR_LX(sq) > BAND_RIGHT) {
      continue;
    }
    col = squareColumn[sq];
    cellTL = constr_getCellAtOffset(col, -2);
    cellTR = constr_getCellAtOffset(col + 1, -2);
    heightL = constr_sampleCorner(col, -1, &cellBL) / 3;
    heightR = constr_sampleCorner(col + 1, -1, &cellBR) / 3;
    flags = constr_getFlagsAtOffset(col, -1);
    if (flags & MAPF_DIAGONAL) {
      topColour = constr_compute2(cellBL, cellBR, cellTL, flags, 1);
      ovc07_fillTriangle(BAND_FAR_LX(sq), BAND_FAR_Y(0) - heightL, BAND_FAR_RX(sq),
                         BAND_FAR_Y(0) - heightR, BAND_FAR_LX(sq), 54, topColour, &BlitRects[3]);
      colour = constr_compute2(cellTL, cellTR, cellBR, flags, 2);
      ovc07_fillTriangle(BAND_FAR_RX(sq), BAND_FAR_Y(0) - heightR, BAND_FAR_LX(sq), 54,
                         BAND_FAR_RX(sq), 54, colour, &BlitRects[3]);
    } else {
      topColour = constr_compute2(cellBL, cellBR, cellTR, flags, 2);
      ovc07_fillTriangle(BAND_FAR_LX(sq), BAND_FAR_Y(0) - heightL, BAND_FAR_RX(sq),
                         BAND_FAR_Y(0) - heightR, BAND_FAR_RX(sq), 54, topColour, &BlitRects[3]);
      colour = constr_compute2(cellTL, cellTR, cellBL, flags, 1);
      ovc07_fillTriangle(BAND_FAR_LX(sq), BAND_FAR_Y(0) - heightL, BAND_FAR_LX(sq), 54,
                         BAND_FAR_RX(sq), 54, colour, &BlitRects[3]);
    }
    if (constr_checkPlacement(col + CURSOR_X, CURSOR_Y)) {
      ovc07_clipAndDrawLine(BAND_FAR_LX(sq), BAND_FAR_Y(0) - heightL, BAND_FAR_RX(sq),
                            BAND_FAR_Y(0) - heightR, topColour - 1, &BlitRects[3]);
    }
  }
  for (sq = rowBandSquareFirst[0]; sq < (int)rowBandSquareEnd[0]; sq++) {
    col = squareColumn[sq];
    bldType = constr_setHighlightAtOffset(col, 0);
    if (BuildingTypes[bldType].flags & 2) {
      heightL = constr_sampleCorner(col, -1, &cellBL) / 3;
      blit_gradientV(BLD_GFX[bldType][1], BAND_FAR_LX(sq), rowBandOrigin[0] - heightL, 6, 39,
                     6, &BlitRects[3]);
    }
    if (BuildingTypes[bldType].flags & 1) {
      blitGfxRect(BLD_GFX[bldType][2], BAND_FAR_LX(sq), 51, &BlitRects[3], shades[2], 0);
    }
  }
}


/* 36ce:306b */

/* Whether a one-cell thing can stand at map cell (x, y): on the map, neither it nor the cell
   below flooded, and the two cells below it within 9 height steps.  Sets placementStatus
   (2 off-map, 1 flooded, 3 placeable). */
unsigned char constr_checkPlacement(int x, int y)
{
  int highest;
  int heightL;
  int heightR;
  register int lowest;

  if (x < 0 || y < 0 || x + 1 >= MAP_W || y + 1 >= MAP_H) {
    placementStatus = 2;
    return 0;
  }
  if ((GMapFlags[y][x] & MAPF_WATER) || (GMapFlags[y + 1][x] & MAPF_WATER)) {
    placementStatus = 1;
    return 0;
  }
  heightL = GMapCells[y + 1][x];
  heightR = GMapCells[y + 1][x + 1];
  lowest = heightL;
  highest = heightL;
  if (heightR < lowest) {
    lowest = heightR;
  }
  if (heightR > highest) {
    highest = heightR;
  }
  if (highest - lowest < 9) {
    placementStatus = 3;
    return 1;
  }
  return 0;
}


/* 36ce:3172 */

/* How good map cell (x, y) is to build on: 0 flooded, 1 next to water, else 2 (flat) to 4
   (steep) by the shades of its two triangles. */
unsigned char constr_placementQuality(int x, int y)
{
  unsigned char shadeA;
  unsigned char shadeB;
  char cellBL;
  char cellBR;
  char cellTL;
  char cellTR;
  int flags;
  int around;

  flags = GMapFlags[y][x];
  if (flags & MAPF_WATER) {
    return 0;
  }
  around = GMapFlags[y - 1][x - 1] | GMapFlags[y - 1][x] | GMapFlags[y - 1][x + 1] |
           GMapFlags[y][x - 1] | GMapFlags[y][x + 1] |
           GMapFlags[y + 1][x - 1] | GMapFlags[y + 1][x] | GMapFlags[y + 1][x + 1];
  if (around & MAPF_WATER) {
    return 1;
  }
  cellBL = GMapCells[y + 1][x];
  cellBR = GMapCells[y + 1][x + 1];
  cellTL = GMapCells[y][x];
  cellTR = GMapCells[y][x + 1];
  if (flags & MAPF_DIAGONAL) {
    shadeA = driver_compute2(cellTL, cellTR, cellBL);
    shadeB = driver_compute2(cellBL, cellBR, cellTR);
  } else {
    shadeA = driver_compute2(cellTL, cellTR, cellBR);
    shadeB = driver_compute2(cellBL, cellBR, cellTL);
  }
  if (shadeA >= 0xFA || shadeB >= 0xFA) {
    return 4;
  }
  if (shadeA >= 0xF5 || shadeB >= 0xF5) {
    return 3;
  }
  return 2;
}
