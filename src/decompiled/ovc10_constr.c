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
