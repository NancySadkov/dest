/*
 * mapview.c, overlay 10 - the construction view: the perspective map view and the close-up band view.
 * original: 36ce:0000 - 36ce:33e1 (20 functions)
 *
 * The map view (BlitRects[0]) shows nine rows of map cells receding from the cursor
 * (GViewMapX, GViewMapY); row r of the view is map row GViewMapY - r and its squares are
 * mapSquare*[rowMapSquareFirst[r] .. rowMapSquareEnd[r]).  The band view (BlitRects[3]) shows
 * the three nearest rows larger, with the band arrays Square*.  Every square is drawn as two
 * shaded triangles between its four corners; buildings are drawn on top of their squares.
 *
 * Corner heights come from GMapCells relative to ViewBaseHeight, the base height of the view
 * around the cursor (constr_computeViewBaseHeight), and are scaled by depth (bandShadeTable).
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
#define CURSOR_X        ((int16_t)GViewMapX)
#define CURSOR_Y        ((int16_t)GViewMapY)

/* Screen corners of the squares.  The far edge of a square runs from FarLeftX to FarRightX at
   the row's far y, the near edge from NearLeftX to NearRightX at the row's near y. */
#define MAP_FAR_LX(sq)  ((int16_t)mapSquareFarLeftX[sq])
#define MAP_FAR_RX(sq)  ((int16_t)mapSquareFarRightX[sq])
#define MAP_NEAR_LX(sq) ((int16_t)mapSquareNearLeftX[sq])
#define MAP_NEAR_RX(sq) ((int16_t)mapSquareNearRightX[sq])
#define MAP_FAR_Y(row)  ((int16_t)mapRowFarY[row])
#define MAP_NEAR_Y(row) ((int16_t)mapRowNearY[row])

#define BAND_FAR_LX(sq)  ((int16_t)bandSquareFarLeftX[sq])
#define BAND_FAR_RX(sq)  ((int16_t)bandSquareFarRightX[sq])
#define BAND_NEAR_LX(sq) ((int16_t)bandSquareNearLeftX[sq])
#define BAND_NEAR_RX(sq) ((int16_t)bandSquareNearRightX[sq])
#define BAND_FAR_Y(row)  ((int16_t)bandRowFarY[row])
#define BAND_NEAR_Y(row) ((int16_t)bandRowNearY[row])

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

/* Index of screen x of the map view in the per-column tables (columnScreenY, columnSlope,
   columnIsLand). */
#define COLUMN(x)       ((x) - (uint16_t)VIEW_LEFT)

#define SET_GAME_STATE(state) \
  { GGameState = (state); if (DebugVerbose) printf("%d \r", GGameState); }


/* 36ce:0000 */

/* The height of the map cell at column offset `col` and view row `row` from the cursor, or 0
   outside the map. */
int16_t constr_getCellAtOffset(int16_t col, int16_t row)
{
  if (col + CURSOR_X >= MAP_W || col + CURSOR_X < 0 ||
      CURSOR_Y - row >= MAP_H || CURSOR_Y - row < 0) {
    return 0;
  }
  return GMapCells[CURSOR_Y - row][col + CURSOR_X];
}


/* 36ce:0080 */

/* The low byte of the map flags at (col, row) from the cursor, or MAPF_WATER outside the map. */
unsigned char constr_getFlagsAtOffset(int16_t col, int16_t row)
{
  if (col + CURSOR_X >= MAP_W || col + CURSOR_X < 0 ||
      CURSOR_Y - row >= MAP_H || CURSOR_Y - row < 0) {
    return MAPF_WATER;
  }
  return GMapFlags[CURSOR_Y - row][col + CURSOR_X];
}


/* 36ce:0101 */

/* Store the cell height at (col, row) in *cell and return the corner's screen height: three
   pixels per step above ViewBaseHeight, scaled for the depth of view row `row`. */
int16_t constr_sampleCorner(int16_t col, int16_t row, int16_t far *cell)
{
  int16_t height;

  *cell = constr_getCellAtOffset(col, row);
  height = *cell - ViewBaseHeight;
  height = height * 3;
  return height >= 0 ? height * bandShadeTable[row + 1] >> 4
                     : height * bandShadeTable[row + 1] / 16;
}


/* 36ce:0159 */

/* The building type of the unit at (col, row) from the cursor (0 outside the map); stores
   its level in CellBuildingLevel. */
int16_t constr_buildingAtOffset(int16_t col, int16_t row)
{
  if (col + CURSOR_X >= MAP_W || col + CURSOR_X < 0 ||
      CURSOR_Y - row >= MAP_H || CURSOR_Y - row < 0) {
    return 0;
  }
  CellBuildingLevel = GUnits[GUnitGrid[col + CURSOR_X][CURSOR_Y - row]].level;
  return GUnits[GUnitGrid[col + CURSOR_X][CURSOR_Y - row]].bldType;
}


/* 36ce:023c */

/* Set ViewBaseHeight, the base height of the view, from the cells around the cursor: the lowest
   of five, but at most 90 pixels below the highest of three. */
void constr_computeViewBaseHeight(void)
{
  int16_t highest;
  int16_t cell;
  int16_t lowest;
  int16_t height;

  ViewBaseHeight = 0;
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
  ViewBaseHeight = lowest / 3;
}


/* 36ce:02f0 */

void constr_redrawMap(void)
{
  if (GOngoingBattle) {
    minimap_drawTerrainPanel();
  } else {
    minimap_drawCells();
  }
  attact_drawAverageBar();
}


/* 36ce:0313 */

/* Copy the staged rectangle `br` (its seg holds the staging buffer) to the screen. */
void blitRect(brect_t far *br)
{
  blitRaw(br->x1, br->y1, br->x2, br->y2, br->seg, 0xA000);
}


/* 36ce:0345 */

/* Copy the screen area of `rect` into its staging buffer, hiding the mouse meanwhile. */
void constr_blitRawToScreen(brect_t far *rect)
{
  uint16_t stageSeg;

  stageSeg = rect->seg;
  rect->seg = 0xA000;
  miceRestoreArea(rect);
  blitRaw(rect->x1, rect->y1, rect->x2, rect->y2, 0xA000, stageSeg);
  miceBlitRect(rect);
  rect->seg = stageSeg;
}


/* 36ce:03a6 */

/* Redraw the terrain panel (in battle) and the map overview through a staging buffer. */
void constr_redrawBattleView(void)
{
  void far *buf;
  uint16_t stageSeg;

  buf = stshAlloc(64015L);
  stageSeg = FP_SEG(alignToSeg(buf));
  if (GOngoingBattle) {
    BlitRects[0].seg = stageSeg;
    miceRestoreArea(&BlitRects[0]);
    minimap_drawTerrainPanel();
    miceBlitRect(&BlitRects[0]);
    blitRect(&BlitRects[0]);
    miceUpdate();
    BlitRects[0].seg = 0xA000;
  }
  if (!GOngoingBattle || !draw_textArena()) {
    BlitRects[3].seg = stageSeg;
    miceRestoreArea(&BlitRects[3]);
    minimap_drawCells();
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
unsigned char constr_shadeTriangle(unsigned char a, unsigned char b, unsigned char c,
                              unsigned char flags, unsigned char half)
{
  return (flags & half) ? COL_WATER : driver_terrainShadeSloped(a, b, c);
}


/* 36ce:04c4 */

/* As constr_shadeTriangle, without the slope term (for the front faces). */
unsigned char constr_shadeFrontTriangle(unsigned char a, unsigned char b, unsigned char c,
                              unsigned char flags, unsigned char half)
{
  return (flags & half) ? COL_WATER : driver_terrainShadeFlat(a, b, c);
}


/* 36ce:04e9 */

/* Draw the front faces of the nearest map row (row 0) down to the bottom of the view, the
   placement outline along their top edge, and the fences/walls (building flag 2) of the row. */
void constr_drawFrontRow(brect_t far *clip)
{
  int16_t bldType;
  int16_t frontL;
  int16_t frontR;
  int16_t cellL;
  int16_t cellR;
  int16_t heightL;
  int16_t heightR;
  int16_t colourA;
  int16_t colourB;
  unsigned char flags;
  int16_t sq;
  int16_t col;

  for (sq = rowMapSquareFirst[0]; sq < (int16_t)rowMapSquareEnd[0]; sq++) {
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
      colourA = constr_shadeFrontTriangle(cellL, cellR, frontL, flags, 1);
      shapes_fillTriangle(MAP_FAR_LX(sq), MAP_FAR_Y(0) - heightL, MAP_FAR_RX(sq),
                         MAP_FAR_Y(0) - heightR, MAP_FAR_LX(sq), 150, colourA, clip);
      colourB = constr_shadeFrontTriangle(frontL, frontR, cellR, flags, 2);
      shapes_fillTriangle(MAP_FAR_RX(sq), MAP_FAR_Y(0) - heightR, MAP_FAR_LX(sq), 150,
                         MAP_FAR_RX(sq), 150, colourB, clip);
    } else {
      colourA = constr_shadeFrontTriangle(cellL, cellR, frontR, flags, 2);
      shapes_fillTriangle(MAP_FAR_LX(sq), MAP_FAR_Y(0) - heightL, MAP_FAR_RX(sq),
                         MAP_FAR_Y(0) - heightR, MAP_FAR_RX(sq), 150, colourA, clip);
      colourB = constr_shadeFrontTriangle(frontL, frontR, cellL, flags, 1);
      shapes_fillTriangle(MAP_FAR_LX(sq), MAP_FAR_Y(0) - heightL, MAP_FAR_LX(sq), 150,
                         MAP_FAR_RX(sq), 150, colourB, clip);
    }
    if (constr_checkPlacement(col + CURSOR_X, CURSOR_Y)) {
      shapes_clipAndDrawLine(MAP_FAR_LX(sq), MAP_FAR_Y(0) - heightL, MAP_FAR_RX(sq),
                            MAP_FAR_Y(0) - heightR, colourA - 2, clip);
      shapes_clipAndDrawLine(MAP_FAR_LX(sq), MAP_FAR_Y(0) - heightL + 1, MAP_FAR_RX(sq),
                            MAP_FAR_Y(0) - heightR + 1, colourA - 1, clip);
    }
  }
  for (sq = rowMapSquareFirst[0]; sq < (int16_t)rowMapSquareEnd[0]; sq++) {
    col = mapSquareColumn[sq];
    bldType = constr_buildingAtOffset(col, 0);
    if (bldType == 0) {
      continue;
    }
    heightL = constr_sampleCorner(col, -1, &cellL);
    if (BuildingTypes[bldType].flags & BLDF_WALL_NS) {
      blit_gradientV(BLD_GFX[bldType][1], MAP_FAR_LX(sq), bandOrigin[0] - heightL, 16, 99, 16,
                     clip);
      sprite_fillGridColumn(mapSquareFarLeftX[sq] - VIEW_LEFT);
    }
  }
}


/* 36ce:08ee */

/* Blit the front-row objects (building flags 1 or 4) of the nearest map row into `rect`. */
void constr_blitRowObjects(brect_t far *rect)
{
  int16_t bldType;
  int16_t sq;
  int16_t col;

  for (sq = rowMapSquareFirst[0]; sq < (int16_t)rowMapSquareEnd[0]; sq++) {
    col = mapSquareColumn[sq];
    if (col + 47 < VIEW_LEFT || col > VIEW_RIGHT) {
      continue;
    }
    bldType = constr_buildingAtOffset(col, 0);
    if (BuildingTypes[bldType].flags & (BLDF_WALL_EW | BLDF_BRIDGE_EW)) {
      blitGfxRect(BLD_GFX[bldType][2], MAP_FAR_LX(sq), 144, rect, 16, 0);
    }
  }
}


/* 36ce:0995 */

/* Draw the map view into BlitRects[0] (the band view and terrain panel in battle): the
   landscape backdrop, the terrain of the nine rows from back to front with their buildings,
   the front faces of row 0, the per-x tables of the front row and the cursor position. */
void constr_drawMapView(void)
{
  uint16_t savedSeg;
  int16_t step;
  int16_t total;
  int16_t blocked;
  unsigned char flags;
  int16_t bldType;
  int16_t bias;
  uint16_t scroll;
  unsigned char shades[6] = { 0x10, 0x0C, 0x06, 0x04, 0x02, 0x01 };
  /* The table has six entries, but the rows run to 8 and the faces of a row also use the next
     row's shade: the original reads past the table into the locals above it in its frame
     (shades at [bp-16h], scroll at [bp-10h], bias at [bp-0Eh]), so rows 6..9 take scroll's
     low and high byte, then bias's. */
#define SHADE(i) ((i) < 6 ? shades[i] : (i) == 6 ? (unsigned char)scroll \
                  : (i) == 7 ? (unsigned char)(scroll >> 8) : (i) == 8 ? (unsigned char)bias \
                  : (unsigned char)((uint16_t)bias >> 8))
  int16_t heightL;
  int16_t heightR;
  int16_t heightTL;
  int16_t heightTR;
  int16_t heightBL;
  int16_t heightBR;
  int16_t cellTL;
  int16_t cellTR;
  int16_t cellBL;
  int16_t cellBR;
  int16_t col;
  int16_t lowest;
  int16_t colour;
  int16_t x;
  int16_t topY;
  int16_t slope;
  int16_t width;
  unsigned char pass;
  char text[80];
  int16_t sq;
  int16_t row;

  if (GOngoingBattle) {
    constr_drawBandView();
    minimap_drawTerrainPanel();
    attact_drawAverageBar();
    return;
  }
  minimap_drawCells();
  constr_computeViewBaseHeight();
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
    for (sq = rowMapSquareFirst[row]; sq < (int16_t)rowMapSquareEnd[row]; sq++) {
      col = mapSquareColumn[sq];
      heightTL = constr_sampleCorner(col, row - 1, &cellTL);
      heightTR = constr_sampleCorner(col + 1, row - 1, &cellTR);
      heightBL = constr_sampleCorner(col, row, &cellBL);
      heightBR = constr_sampleCorner(col + 1, row, &cellBR);
      flags = constr_getFlagsAtOffset(col, row);
      if (!(flags & MAPF_DIAGONAL)) {
        if (col < 0) {
          colour = constr_shadeTriangle(cellTL, cellTR, cellBL, flags, 1);
          shapes_fillTriangle(PT_BL, PT_TL, PT_TR, colour, &BlitRects[0]);
          colour = constr_shadeTriangle(cellBL, cellBR, cellTR, flags, 2);
          shapes_fillTriangle(PT_BL, PT_BR, PT_TR, colour, &BlitRects[0]);
        } else {
          colour = constr_shadeTriangle(cellBL, cellBR, cellTR, flags, 2);
          shapes_fillTriangle(PT_BL, PT_BR, PT_TR, colour, &BlitRects[0]);
          colour = constr_shadeTriangle(cellTL, cellTR, cellBL, flags, 1);
          shapes_fillTriangle(PT_BL, PT_TL, PT_TR, colour, &BlitRects[0]);
        }
      } else {
        if (col < 0) {
          colour = constr_shadeTriangle(cellBL, cellBR, cellTL, flags, 1);
          shapes_fillTriangle(PT_BL, PT_BR, PT_TL, colour, &BlitRects[0]);
          colour = constr_shadeTriangle(cellTL, cellTR, cellBR, flags, 2);
          shapes_fillTriangle(PT_BR, PT_TL, PT_TR, colour, &BlitRects[0]);
        } else {
          colour = constr_shadeTriangle(cellTL, cellTR, cellBR, flags, 2);
          shapes_fillTriangle(PT_BR, PT_TL, PT_TR, colour, &BlitRects[0]);
          colour = constr_shadeTriangle(cellBL, cellBR, cellTL, flags, 1);
          shapes_fillTriangle(PT_BL, PT_BR, PT_TL, colour, &BlitRects[0]);
        }
      }
    }
    if (row > 5) {
      continue;
    }
    /* the buildings: those with flags2 bit 0x800 in the first pass, the others in the second */
    for (pass = 0; pass <= 1; pass++) {
      for (sq = rowMapSquareFirst[row]; sq < (int16_t)rowMapSquareEnd[row]; sq++) {
        col = mapSquareColumn[sq];
        bldType = constr_buildingAtOffset(col, row);
        SET_GAME_STATE(0x37);
        if (bldType >= 248) {
          printf("Bad House # %d \r", bldType);
          biosReadKey();
          continue;
        }
        if (bldType == 0) {
          continue;
        }
        if (!((!pass && (BuildingTypes[bldType].flags2 & BLDF2_GROUND)) ||
              (pass && !(BuildingTypes[bldType].flags2 & BLDF2_GROUND)))) {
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
          if (BuildingTypes[bldType].flags2 & BLDF2_TREE) {
            blitGfxRect(BLD_GFX[bldType][GSeason], MAP_FAR_LX(sq), bandOrigin[row] - lowest,
                        &BlitRects[0], SHADE(row), 0);
          } else if (BLD_RUIN[bldType][mapSquareSide[sq]] && row <= 2 && CellBuildingLevel < 8) {
            /* a damaged building: the ruin, with the intact sprite dithered over it */
            blitGfxRect(BLD_RUIN[bldType][mapSquareSide[sq]], MAP_FAR_LX(sq),
                        bandOrigin[row] - lowest, &BlitRects[0], SHADE(row), 0);
            if (CellBuildingLevel > 1) {
              gfxRlePrepare(BLD_GFX[bldType][mapSquareSide[sq]], MAP_FAR_LX(sq),
                            bandOrigin[row] - lowest, &BlitRects[0], SHADE(row), 0, 0,
                            CellBuildingLevel * 255 / 8, 0);
            }
          } else {
            blitGfxRect(BLD_GFX[bldType][mapSquareSide[sq]], MAP_FAR_LX(sq),
                        bandOrigin[row] - lowest, &BlitRects[0], SHADE(row), 0);
          }
          continue;
        }
        /* walls and fences, drawn as textured faces along the square's edges */
        if (BuildingTypes[bldType].flags & BLDF_FARM) {
          for (step = 0; step < 6; step++) {
            blit_gradientBand(BLD_GFX[bldType][1], BLD_RUIN[bldType][1],
                              MAP_FAR_LX(sq) * (5 - step) / 5 + MAP_FAR_RX(sq) * step / 5,
                              (bandOrigin[row] - heightTL) * (5 - step) / 5 +
                                  (bandOrigin[row] - heightTR) * step / 5,
                              SHADE(row),
                              MAP_NEAR_LX(sq) * (5 - step) / 5 + MAP_NEAR_RX(sq) * step / 5,
                              (bandOrigin[row + 1] - heightBL) * (5 - step) / 5 +
                                  (bandOrigin[row + 1] - heightBR) * step / 5,
                              SHADE(row + 1), &BlitRects[0], CellBuildingLevel);
          }
        }
        if (BuildingTypes[bldType].flags & (BLDF_WALL_NS | BLDF_BRIDGE_NS)) {
          if (MAP_FAR_LX(sq) == MAP_NEAR_LX(sq)) {
            blit_gradientV(BLD_GFX[bldType][1], MAP_FAR_LX(sq), bandOrigin[row] - heightTL,
                           SHADE(row), bandOrigin[row + 1] - heightBL, SHADE(row + 1),
                           &BlitRects[0]);
          } else {
            blit_gradientLine(BLD_GFX[bldType][0], PT_TL, SHADE(row), PT_BL, SHADE(row + 1),
                              &BlitRects[0], 0);
          }
        }
        if (BuildingTypes[bldType].flags & BLDF_BRIDGE_NS) {
          if (MAP_NEAR_RX(sq) == MAP_FAR_RX(sq)) {
            blit_gradientV(BLD_GFX[bldType][1], MAP_FAR_RX(sq), bandOrigin[row] - heightTR,
                           SHADE(row), bandOrigin[row + 1] - heightBR, SHADE(row + 1),
                           &BlitRects[0]);
          } else {
            blit_gradientLine(BLD_GFX[bldType][0], PT_TR, SHADE(row), PT_BR, SHADE(row + 1),
                              &BlitRects[0], 0);
          }
        }
        if ((BuildingTypes[bldType].flags & BLDF_BRIDGE_EW) ||
            ((BuildingTypes[bldType].flags & BLDF_WALL_EW) && row != 0)) {
          blit_gradientLine(BLD_GFX[bldType][0], PT_TL, SHADE(row), PT_TR, SHADE(row),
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
  constr_drawFrontRow(&BlitRects[0]);

  /* the screen y, slope and walkability of every x column of the front row */
  total = 0;
  blocked = 0;
  for (sq = rowMapSquareFirst[0]; sq < (int16_t)rowMapSquareEnd[0]; sq++) {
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
        columnIsLand[COLUMN(x)] = 0;
        if (flags & MAPF_WATER) {
          blocked++;
        }
        total++;
      } else {
        columnIsLand[COLUMN(x)] = 1;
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
    blitText(stsprintf(text, "(%d, %d)", alignUp4(GViewMapX), GViewMapY),
             *(font_t far * far *)&Font02, 0x13F, 0xE0);
  }
  TextBlitDstSeg = savedSeg;
  agnt_freeAudioCuts();
  GGameState = 0x27;
  if (DebugVerbose) {
    printf("x:%d y:%d  %x %x %x %x   %x %x %x %x    \r", GViewMapX, GViewMapY,
           (uint16_t)GMapFlags[CURSOR_Y][CURSOR_X - 2] >> 4 & 0xF,
           (uint16_t)GMapFlags[CURSOR_Y][CURSOR_X - 1] >> 4 & 0xF,
           (uint16_t)GMapFlags[CURSOR_Y][CURSOR_X] >> 4 & 0xF,
           (uint16_t)GMapFlags[CURSOR_Y][CURSOR_X + 1] >> 4 & 0xF,
           GMapFlags[CURSOR_Y + 1][CURSOR_X - 2] & MAPF_WATER,
           GMapFlags[CURSOR_Y + 1][CURSOR_X - 1] & MAPF_WATER,
           GMapFlags[CURSOR_Y + 1][CURSOR_X] & MAPF_WATER,
           GMapFlags[CURSOR_Y + 1][CURSOR_X + 1] & MAPF_WATER);
  }
  attact_drawAverageBar();
}
#undef SHADE


/* 36ce:1db4 */

/* Redraw the map view through a staging buffer and copy it and the band view to the screen. */
void constr_flushDirtyRects(void)
{
  void far *buf;
  uint16_t stageSeg;

  buf = stshAlloc(64015L);
  stageSeg = FP_SEG(alignToSeg(buf));
  BlitRects[0].seg = stageSeg;
  BlitRects[3].seg = stageSeg;
  miceRestoreArea(&BlitRects[0]);
  miceRestoreArea(&BlitRects[3]);
  constr_drawMapView();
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
void constr_redrawBandView(void)
{
  void far *buf;
  uint16_t stageSeg;

  buf = stshAlloc(64015L);
  stageSeg = FP_SEG(alignToSeg(buf));
  BlitRects[3].seg = stageSeg;
  miceRestoreArea(&BlitRects[3]);
  constr_drawBandView();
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
  uint16_t stageSeg;

  buf = stshAlloc(64015L);
  stageSeg = FP_SEG(alignToSeg(buf));
  BlitRects[0].seg = stageSeg;
  BlitRects[3].seg = stageSeg;
  GGameState = 0x22;
  constr_drawMapView();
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
void constr_drawBandView(void)
{
  int16_t bias;
  int16_t scroll;
  unsigned char shades[6] = { 0x10, 0x0C, 0x06, 0x04, 0x02, 0x01 };
  int16_t bldType;
  int16_t heightL;
  int16_t heightR;
  int16_t heightTL;
  int16_t heightTR;
  int16_t heightBL;
  int16_t heightBR;
  int16_t cellTL;
  int16_t cellTR;
  int16_t cellBL;
  int16_t cellBR;
  int16_t col;
  int16_t lowest;
  int16_t topColour;
  int16_t colour;
  unsigned char flags;
  int16_t sq;
  int16_t row;

  if (!draw_textArena()) {
    minimap_drawCells();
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
  constr_computeViewBaseHeight();

#define PT_TL  BAND_FAR_LX(sq), BAND_FAR_Y(row) - heightTL
#define PT_TR  BAND_FAR_RX(sq), BAND_FAR_Y(row) - heightTR
#define PT_BL  BAND_NEAR_LX(sq), BAND_NEAR_Y(row) - heightBL
#define PT_BR  BAND_NEAR_RX(sq), BAND_NEAR_Y(row) - heightBR
  for (row = 2; row >= 0; row--) {
    for (sq = rowBandSquareFirst[row]; sq < (int16_t)rowBandSquareEnd[row]; sq++) {
      col = squareColumn[sq];
      heightTL = constr_sampleCorner(col, row - 1, &cellTL) / 3;
      heightTR = constr_sampleCorner(col + 1, row - 1, &cellTR) / 3;
      heightBL = constr_sampleCorner(col, row, &cellBL) / 3;
      heightBR = constr_sampleCorner(col + 1, row, &cellBR) / 3;
      flags = constr_getFlagsAtOffset(col, row);
      if (!(flags & MAPF_DIAGONAL)) {
        if (col < 0) {
          colour = constr_shadeTriangle(cellTL, cellTR, cellBL, flags, 1);
          shapes_fillTriangle(PT_BL, PT_TL, PT_TR, colour, &BlitRects[3]);
          colour = constr_shadeTriangle(cellBL, cellBR, cellTR, flags, 2);
          shapes_fillTriangle(PT_BL, PT_BR, PT_TR, colour, &BlitRects[3]);
        } else {
          colour = constr_shadeTriangle(cellBL, cellBR, cellTR, flags, 2);
          shapes_fillTriangle(PT_BL, PT_BR, PT_TR, colour, &BlitRects[3]);
          colour = constr_shadeTriangle(cellTL, cellTR, cellBL, flags, 1);
          shapes_fillTriangle(PT_BL, PT_TL, PT_TR, colour, &BlitRects[3]);
        }
      } else {
        if (col < 0) {
          colour = constr_shadeTriangle(cellBL, cellBR, cellTL, flags, 1);
          shapes_fillTriangle(PT_BL, PT_BR, PT_TL, colour, &BlitRects[3]);
          colour = constr_shadeTriangle(cellTL, cellTR, cellBR, flags, 2);
          shapes_fillTriangle(PT_BR, PT_TL, PT_TR, colour, &BlitRects[3]);
        } else {
          colour = constr_shadeTriangle(cellTL, cellTR, cellBR, flags, 2);
          shapes_fillTriangle(PT_BR, PT_TL, PT_TR, colour, &BlitRects[3]);
          colour = constr_shadeTriangle(cellBL, cellBR, cellTL, flags, 1);
          shapes_fillTriangle(PT_BL, PT_BR, PT_TL, colour, &BlitRects[3]);
        }
      }
    }
    for (sq = rowBandSquareFirst[row]; sq < (int16_t)rowBandSquareEnd[row]; sq++) {
      col = squareColumn[sq];
      bldType = constr_buildingAtOffset(col, row);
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
        if (BuildingTypes[bldType].flags2 & BLDF2_TREE) {
          blitGfxRect(BLD_GFX[bldType][GSeason], BAND_FAR_LX(sq), rowBandOrigin[row] - lowest,
                      &BlitRects[3], shades[row + 2], 0);
        } else if (BLD_RUIN[bldType][squareSide[sq]] && row <= 1 && CellBuildingLevel <= 7) {
          blitGfxRect(BLD_RUIN[bldType][squareSide[sq]], BAND_FAR_LX(sq),
                      rowBandOrigin[row] - lowest, &BlitRects[3], shades[row + 2], 0);
          if (CellBuildingLevel > 1) {
            gfxRlePrepare(BLD_GFX[bldType][squareSide[sq]], BAND_FAR_LX(sq),
                          rowBandOrigin[row] - lowest, &BlitRects[3], shades[row + 2], 0, 0,
                          CellBuildingLevel * 255 / 8, 0);
          }
        } else {
          blitGfxRect(BLD_GFX[bldType][squareSide[sq]], BAND_FAR_LX(sq),
                      rowBandOrigin[row] - lowest, &BlitRects[3], shades[row + 2], 0);
        }
        continue;
      }
      if (BuildingTypes[bldType].flags & (BLDF_WALL_NS | BLDF_BRIDGE_NS)) {
        if (BAND_FAR_LX(sq) == BAND_NEAR_LX(sq)) {
          blit_gradientV(BLD_GFX[bldType][1], BAND_FAR_LX(sq), rowBandOrigin[row] - heightTL,
                         shades[row + 2], rowBandOrigin[row + 1] - heightBL, shades[row + 3],
                         &BlitRects[3]);
        } else {
          blit_gradientLine(BLD_GFX[bldType][0], PT_TL, shades[row + 2], PT_BL, shades[row + 3],
                            &BlitRects[3], 0);
        }
      }
      if (BuildingTypes[bldType].flags & BLDF_BRIDGE_NS) {
        if (BAND_NEAR_RX(sq) == BAND_FAR_RX(sq)) {
          blit_gradientV(BLD_GFX[bldType][1], BAND_FAR_RX(sq), rowBandOrigin[row] - heightTR,
                         shades[row + 2], rowBandOrigin[row + 1] - heightBR, shades[row + 3],
                         &BlitRects[3]);
        } else {
          blit_gradientLine(BLD_GFX[bldType][0], PT_TR, shades[row + 2], PT_BR, shades[row + 3],
                            &BlitRects[3], 0);
        }
      }
      if ((BuildingTypes[bldType].flags & BLDF_BRIDGE_EW) ||
          ((BuildingTypes[bldType].flags & BLDF_WALL_EW) && row != 0)) {
        blit_gradientLine(BLD_GFX[bldType][0], PT_TL, shades[row + 2], PT_TR, shades[row + 2],
                          &BlitRects[3], 0);
      }
    }
  }
#undef PT_TL
#undef PT_TR
#undef PT_BL
#undef PT_BR

  /* the front faces of the nearest row (as constr_drawFrontRow; here cellTL/TR hold the cells
     in front of the view, cellBL/BR the front edge of row 0) */
  for (sq = rowBandSquareFirst[0]; sq < (int16_t)rowBandSquareEnd[0]; sq++) {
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
      topColour = constr_shadeFrontTriangle(cellBL, cellBR, cellTL, flags, 1);
      shapes_fillTriangle(BAND_FAR_LX(sq), BAND_FAR_Y(0) - heightL, BAND_FAR_RX(sq),
                         BAND_FAR_Y(0) - heightR, BAND_FAR_LX(sq), 54, topColour, &BlitRects[3]);
      colour = constr_shadeFrontTriangle(cellTL, cellTR, cellBR, flags, 2);
      shapes_fillTriangle(BAND_FAR_RX(sq), BAND_FAR_Y(0) - heightR, BAND_FAR_LX(sq), 54,
                         BAND_FAR_RX(sq), 54, colour, &BlitRects[3]);
    } else {
      topColour = constr_shadeFrontTriangle(cellBL, cellBR, cellTR, flags, 2);
      shapes_fillTriangle(BAND_FAR_LX(sq), BAND_FAR_Y(0) - heightL, BAND_FAR_RX(sq),
                         BAND_FAR_Y(0) - heightR, BAND_FAR_RX(sq), 54, topColour, &BlitRects[3]);
      colour = constr_shadeFrontTriangle(cellTL, cellTR, cellBL, flags, 1);
      shapes_fillTriangle(BAND_FAR_LX(sq), BAND_FAR_Y(0) - heightL, BAND_FAR_LX(sq), 54,
                         BAND_FAR_RX(sq), 54, colour, &BlitRects[3]);
    }
    if (constr_checkPlacement(col + CURSOR_X, CURSOR_Y)) {
      shapes_clipAndDrawLine(BAND_FAR_LX(sq), BAND_FAR_Y(0) - heightL, BAND_FAR_RX(sq),
                            BAND_FAR_Y(0) - heightR, topColour - 1, &BlitRects[3]);
    }
  }
  for (sq = rowBandSquareFirst[0]; sq < (int16_t)rowBandSquareEnd[0]; sq++) {
    col = squareColumn[sq];
    bldType = constr_buildingAtOffset(col, 0);
    if (BuildingTypes[bldType].flags & BLDF_WALL_NS) {
      heightL = constr_sampleCorner(col, -1, &cellBL) / 3;
      blit_gradientV(BLD_GFX[bldType][1], BAND_FAR_LX(sq), rowBandOrigin[0] - heightL, 6, 39,
                     6, &BlitRects[3]);
    }
    if (BuildingTypes[bldType].flags & BLDF_WALL_EW) {
      blitGfxRect(BLD_GFX[bldType][2], BAND_FAR_LX(sq), 51, &BlitRects[3], shades[2], 0);
    }
  }
}


/* 36ce:306b */

/* Whether a one-cell thing can stand at map cell (x, y): on the map, neither it nor the cell
   below flooded, and the two cells below it within 9 height steps.  Sets placementStatus
   (2 off-map, 1 flooded, 3 placeable). */
unsigned char constr_checkPlacement(int16_t x, int16_t y)
{
  int16_t highest;
  int16_t heightL;
  int16_t heightR;
  register int16_t lowest;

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
unsigned char constr_placementQuality(int16_t x, int16_t y)
{
  unsigned char shadeA;
  unsigned char shadeB;
  char cellBL;
  char cellBR;
  char cellTL;
  char cellTR;
  int16_t flags;
  int16_t around;

  flags = GMapFlags[y][x];
  if (flags & MAPF_WATER) {
    return 0;
  }
  /* A cell of the top row asks for row -1.  GMapFlags[y][x] is far pointer arithmetic, which
     wraps within the array's segment (its offset is 0..15): row -1 is read 64K - 296 bytes past
     the start of the array, not before it.  MK_FP keeps that wrap where pointers are flat. */
#define FLAGS_ABOVE(col) \
    (*(int16_t far *)MK_FP(FP_SEG(GMapFlags), \
                           FP_OFF(GMapFlags) + (y - 1) * (int16_t)sizeof(*GMapFlags) + (col) * 2))
  around = FLAGS_ABOVE(x - 1) | FLAGS_ABOVE(x) | FLAGS_ABOVE(x + 1) |
           GMapFlags[y][x - 1] | GMapFlags[y][x + 1] |
           GMapFlags[y + 1][x - 1] | GMapFlags[y + 1][x] | GMapFlags[y + 1][x + 1];
#undef FLAGS_ABOVE
  if (around & MAPF_WATER) {
    return 1;
  }
  cellBL = GMapCells[y + 1][x];
  cellBR = GMapCells[y + 1][x + 1];
  cellTL = GMapCells[y][x];
  cellTR = GMapCells[y][x + 1];
  if (flags & MAPF_DIAGONAL) {
    shadeA = driver_terrainShadeFlat(cellTL, cellTR, cellBL);
    shadeB = driver_terrainShadeFlat(cellBL, cellBR, cellTR);
  } else {
    shadeA = driver_terrainShadeFlat(cellTL, cellTR, cellBR);
    shadeB = driver_terrainShadeFlat(cellBL, cellBR, cellTL);
  }
  if (shadeA >= 0xFA || shadeB >= 0xFA) {
    return 4;
  }
  if (shadeA >= 0xF5 || shadeB >= 0xF5) {
    return 3;
  }
  return 2;
}
