/*
 * ovc13_panel.c - the map window and the overview panel.
 * original: 3d16:0000 - 3d16:1f4f (20 functions)
 *
 * The map window (BlitRects[0]) shows WIN_COLS x WIN_ROWS map cells starting at
 * (MapOriginX, MapOriginY), each cell 2 x 3 pixels with its top left corner at screen (12, 7).
 * The overview panel (BlitRects[3]) shows PANEL_COLS + 1 x PANEL_ROWS + 1 cells from
 * (PanelGridX, PanelGridY) at screen (0xef, 7).  Both are centred on the view centre
 * (GfxRndSeed, GfxRndSeed2).  Terrain is drawn as two shaded triangles per cell; units are
 * one-pixel bars, leaders and highlighted buildings three-row bars.
 */
#include "recovered.h"


#define MAP_W       148                 /* map columns (GMapCells / GMapFlags row length) */
#define MAP_H       60                  /* map rows */
#define SCREEN_W    320
#define SCREEN_SEG  0xa000

#define WIN_COLS    106                 /* map window size in cells */
#define WIN_ROWS    48
#define PANEL_COLS  34                  /* overview panel size in cells, minus one */
#define PANEL_ROWS  15

#define NO_LEADER   0xff
#define FIRST_BUILDING_UNIT 0xf8        /* GUnits below this index are not buildings */
#define FILTER_NONE 0xff                /* unitTypeFilter / partyFilter: no filter */
#define FILTER_ANY_LEVEL 0xfe           /* unitTypeFilter: any level */
#define HIGHLIGHT_NONE    0xff          /* Highlight1: nothing highlighted (show leaders) */
#define HIGHLIGHT_DAMAGED 0xfe          /* Highlight1: damaged buildings (level < 8) */

/* map cell flag bits (GMapFlags) */
#define CELL_EXPLORED   0x0008
#define CELL_TRIANGLES  0x0004          /* the cell is split along the other diagonal */
#define CELL_BORDERS    0xc000          /* territory border bits, 2 bits */

/* palette entries; 0xef, 0xee and 0xeb flash (ovc13_flashPalette) */
#define COL_ENGAGED     0xef
#define COL_ALERT       0xee
#define COL_STATUS      0xeb
#define COL_ENEMY       0xea
#define COL_OWN         0xff
#define COL_SHADOW      0xec
#define COL_MARKER      0x75
#define COL_CURSOR      0xe0
#define COL_BORDER      0xfd

/* Entity fields that the agnt_t layout does not name. */
#define ENT_STATUS(e)   AGNT_WORD(e, frames, 1)     /* +0x14: bit 0 drawn as COL_STATUS */
#define ENT_ENGAGED(e)  AGNT_FIELD(e, entity, 1)    /* +0x18: engaged in combat */
#define ENT_PARTY(e)    AGNT_FIELD(e, entity, 3)    /* +0x1a: owning leader */
#define ENT_ORDERS(e)   AGNT_FIELD(e, flags32, 1)   /* +0x33: bit 0 drawn as COL_ALERT */

/* The BIOS tick counter (0040:006C). */
#define BDA_TICKS (**(unsigned long far * far *)&BDA_DailyTimeCounter)

/* The far pointer a far_t variable holds. */
#define FAR_PTR(var) (*(void far * far *)&(var))

/* The six animation frames blitted by ovc13_blitAnimFrame. */
#define ANIM_FRAMES ((cte_t far * far *)&blitFrameOfs)


/* 3d16:0000 */

/* Blit the next frame of the six-frame animation at screen (211, 175). */
void ovc13_blitAnimFrame(void)
{
  if (GMenuFlag == 0) {
    blitFrameTick = BDA_TICKS;
    if (blitFrameIndex >= 6) {
      blitFrameIndex = 0;
    }
    blitLoadRleGfx(ANIM_FRAMES[blitFrameIndex], MK_FP(SCREEN_SEG, 175 * SCREEN_W + 211));
    blitFrameIndex++;
  }
}


/* 3d16:005b */

/* Called while idle: every 9 ticks toggle the three flashing palette entries, and every 4 ticks
   advance the animation when the map view is up. */
void ovc13_flashPalette(void)
{
  unsigned char flash[3][6] = {
    { 0x3F, 0x00, 0x00, 0x3F, 0x3F, 0x3F },     /* COL_ENGAGED: red / white */
    { 0x20, 0x20, 0x20, 0x3F, 0x3F, 0x3F },     /* COL_ALERT: grey / white */
    { 0x3F, 0x28, 0x00, 0x3F, 0x30, 0x00 }      /* COL_STATUS: orange / yellow */
  };
  int rect[5] = { 211, 175, 223, 178, SCREEN_SEG };    /* a brect_t */

  if (attact_tickDelta(flashTick) >= 9) {
    flashTick = BDA_TICKS;
    FlashToggle = !FlashToggle;
    vgaSetPalette(flash[0] + FlashToggle * 3, COL_ENGAGED, 1);
    vgaSetPalette(flash[1] + FlashToggle * 3, COL_ALERT, 1);
    vgaSetPalette(flash[2] + FlashToggle * 3, COL_STATUS, 1);
  }
  if (!noAnimBlit && !GPaused && mapViewActive == 1 && attact_tickDelta(blitFrameTick) >= 4) {
    miceRestoreArea((brect_t far *)rect);
    ovc13_blitAnimFrame();
    miceBlitRect((brect_t far *)rect);
  }
}


/* 3d16:0186 */

/* The pixel at (x, y) of the 320-wide surface whose segment `surface` holds. */
unsigned char ovc13_readPixel(int x, int y, brect_t far *surface)
{
  return ((unsigned char far *)MK_FP(surface->seg, 0))[x + y * SCREEN_W];
}


/* 3d16:01a4 */

/* The terrain height of map window cell (x, y), 0 outside the map. */
int ovc13_cellAt(int x, int y)
{
  if (x + MapOriginX >= MAP_W || x + MapOriginX < 0
      || MapOriginY + y >= MAP_H || MapOriginY + y < 0) {
    return 0;
  }
  return (char)GMapCells[MapOriginY + y][x + MapOriginX];
}


/* 3d16:01fb */

/* The GMapFlags word of map window cell (x, y), 0 outside the map. */
int ovc13_cellFlagsAt(int x, int y)
{
  if (x + MapOriginX >= MAP_W || x + MapOriginX < 0
      || MapOriginY + y >= MAP_H || MapOriginY + y < 0) {
    return 0;
  }
  return GMapFlags[MapOriginY + y][x + MapOriginX];
}


/* 3d16:0255 */

/* ovc13_drawPanelEntities with unitTypeFilter / partyFilter applied.  Note: the visibility test
   reads AgntGs[gindex] with gindex never set in this function (a copy of the unfiltered loop
   that lost its assignment); kept as in the original. */
void ovc13_drawPanelEntitiesFiltered(void)
{
  unsigned char colour;
  int row;
  int x;
  int pixY;
  int gindex;
  unsigned i;
  int pixX;

  for (i = 0; i < EntityCount; i++) {
    x = Entities[i].base.x;
    row = Entities[i].base.y + 1;
    if ((ENT_ENGAGED(&Entities[i].base) != 0 || !AgntGs[gindex].ai || DebugVerbose != 0
         || (GMapFlags[row - 1][x] & CELL_EXPLORED))
        && ovc13_entityPassesFilter(i)
        && x >= PanelGridX && x <= PanelGridX + PANEL_COLS
        && row >= PanelGridY && row <= PanelGridY + PANEL_ROWS) {
      pixY = (row - PanelGridY) * 3 + 7;
      pixX = (x - PanelGridX) * 2 + 0xef;
      colour = ovc13_readPixel(pixX, pixY, &BlitRects[3]);
      if (ENT_ENGAGED(&Entities[i].base) != 0) {
        colour = COL_ENGAGED;
      } else if (ENT_STATUS(&Entities[i].base) & 1) {
        colour = COL_STATUS;
      } else if (ENT_ORDERS(&Entities[i].base) & 1) {
        colour = COL_ALERT;
      } else if (colour != COL_ENGAGED && colour != COL_ALERT && colour != COL_STATUS) {
        if (AgntGs[Entities[i].base.gindex].ai != 0) {
          colour = COL_ENEMY;
        } else {
          colour = COL_OWN;
        }
      }
      driver_fillSpan(pixX, pixX, pixY, colour, &BlitRects[3]);
      driver_fillSpan(pixX + 1, pixX + 1, pixY, COL_SHADOW, &BlitRects[3]);
    }
  }
}


/* 3d16:0472 */

/* Draw the visible entities on the overview panel. */
void ovc13_drawPanelEntities(void)
{
  unsigned char colour;
  int row;
  int x;
  int pixY;
  int gindex;
  unsigned i;
  int pixX;

  if (unitTypeFilter != FILTER_NONE) {
    ovc13_drawPanelEntitiesFiltered();
  } else {
    for (i = 0; i < EntityCount; i++) {
      x = Entities[i].base.x;
      row = Entities[i].base.y + 1;
      gindex = Entities[i].base.gindex;
      if ((ENT_ENGAGED(&Entities[i].base) != 0 || !AgntGs[gindex].ai
           || (GMapFlags[row - 1][x] & CELL_EXPLORED))
          && x >= PanelGridX && x <= PanelGridX + PANEL_COLS
          && row >= PanelGridY && row <= PanelGridY + PANEL_ROWS) {
        pixY = (row - PanelGridY) * 3 + 7;
        pixX = (x - PanelGridX) * 2 + 0xef;
        colour = ovc13_readPixel(pixX, pixY, &BlitRects[3]);
        if (ENT_ENGAGED(&Entities[i].base) != 0) {
          colour = COL_ENGAGED;
        } else if (ENT_STATUS(&Entities[i].base) & 1) {
          colour = COL_STATUS;
        } else if (ENT_ORDERS(&Entities[i].base) & 1) {
          colour = COL_ALERT;
        } else if (colour != COL_ENGAGED && colour != COL_ALERT && colour != COL_STATUS) {
          if (AgntGs[Entities[i].base.gindex].ai != 0) {
            colour = COL_ENEMY;
          } else {
            colour = COL_OWN;
          }
        }
        driver_fillSpan(pixX, pixX, pixY, colour, &BlitRects[3]);
        driver_fillSpan(pixX + 1, pixX + 1, pixY, COL_SHADOW, &BlitRects[3]);
      }
    }
  }
}


/* 3d16:06a2 */

/* Draw the visible leaders on the overview panel; the player's leader gets a wider bar. */
void ovc13_drawPanelLeaders(void)
{
  unsigned char leader;
  int y;
  int x;
  unsigned char selected;
  int pixX;
  int pixY;

  selected = manage_findFirstLeader();
  for (leader = 0; leader < GLeaderCount; leader++) {
    if (GLeaderSheets[leader]->active != 0) {
      x = GLeaderSheets[leader]->x;
      y = GLeaderSheets[leader]->y;
      if ((!GLeaderSheets[leader]->faction || DebugVerbose != 0
           || (GMapFlags[y][x] & CELL_EXPLORED))
          && x >= PanelGridX && x <= PanelGridX + PANEL_COLS
          && y + 1 >= PanelGridY && y <= PanelGridY + PANEL_ROWS) {
        pixY = (y - PanelGridY) * 3 + 9;
        pixX = (x - PanelGridX) * 2 + 0xed;
        if (selected == leader) {
          driver_fillSpan(pixX - 2, pixX + 5, pixY, COL_MARKER, &BlitRects[3]);
          driver_fillSpan(pixX - 2, pixX + 5, pixY + 1, COL_MARKER, &BlitRects[3]);
          driver_fillSpan(pixX - 2, pixX + 5, pixY + 2, COL_MARKER, &BlitRects[3]);
        } else {
          driver_fillSpan(pixX, pixX + 3, pixY, COL_MARKER, &BlitRects[3]);
          driver_fillSpan(pixX, pixX + 3, pixY + 1, COL_MARKER, &BlitRects[3]);
          driver_fillSpan(pixX, pixX + 3, pixY + 2, COL_MARKER, &BlitRects[3]);
        }
      }
    }
  }
}


/* 3d16:0883 */

/* Mark the territory borders of the cell at screen (x, y) of segment `seg`: `aboveBits` are
   the border bits of the cell above, `cellBits` those of the cell itself. */
void ovc13_drawCellBorder(int x, int y, unsigned char aboveBits, unsigned char cellBits,
                          unsigned seg)
{
  unsigned char far *p;

  p = MK_FP(seg, x + y * SCREEN_W);
  if (aboveBits & 1) {
    p[SCREEN_W] = COL_BORDER;
    p[SCREEN_W + 1] = COL_BORDER;
  }
  if (aboveBits & 2) {
    p[0] = COL_BORDER;
    p[SCREEN_W] = COL_BORDER;
  }
  if (cellBits & 2) {
    p[2 * SCREEN_W] = COL_BORDER;
    if (cellBits & 1) {
      p[2 * SCREEN_W + 1] = COL_BORDER;
    }
  }
}


/* 3d16:08ee */

/* Redraw the overview panel around the view centre: terrain, leaders, the view cursor and the
   entities. */
void ovc13_drawCells(void)
{
  unsigned seg;
  int row;
  int pixY;
  int cursorX;
  int cursorY;
  char far *below;
  char far *cur;
  unsigned far *flags;
  unsigned far *above;
  int belowPrev;
  int belowNext;
  int curPrev;
  int curNext;
  unsigned f;
  unsigned fa;
  int pixX;
  int col;

  PanelGridX = GfxRndSeed + -17;
  PanelGridY = GfxRndSeed2 + -8;
  if (PanelGridX < 0) {
    PanelGridX = 0;
  }
  if (PanelGridY < 0) {
    PanelGridY = 0;
  }
  if (PanelGridX + PANEL_COLS > MAP_W - 2) {
    PanelGridX = MAP_W - 2 - PANEL_COLS;
  }
  if (PanelGridY + PANEL_ROWS > MAP_H - 2) {
    PanelGridY = MAP_H - 2 - PANEL_ROWS;
  }
  pixY = 7;
  seg = BlitRects[3].seg;
  for (row = 0; row < PANEL_ROWS + 1; row++, pixY += 3) {
    pixX = 0xef;
    below = (char far *)&GMapCells[PanelGridY + row][PanelGridX] + MAP_W;    /* the row below */
    cur = (char far *)&GMapCells[PanelGridY + row][PanelGridX];
    flags = (unsigned far *)&GMapFlags[PanelGridY + row][PanelGridX];
    if (PanelGridY + row > 0) {
      above = (unsigned far *)&GMapFlags[PanelGridY + row][PanelGridX] - MAP_W;   /* the row above */
    } else {
      above = flags;
    }
    belowNext = *below++;
    curNext = *cur++;
    for (col = 0; col < PANEL_COLS + 1; col++, pixX += 2) {
      belowPrev = belowNext;
      curPrev = curNext;
      belowNext = *below++;
      curNext = *cur++;
      f = *flags++;
      fa = *above++;
      if (f & CELL_TRIANGLES) {
        driver_compute3(pixX, pixY, constr_shadeTriangle(curPrev, curNext, belowPrev, f, 1),
                        constr_shadeTriangle(belowPrev, belowNext, curNext, f, 2), seg);
      } else {
        driver_compute4(pixX, pixY, constr_shadeTriangle(curPrev, curNext, belowNext, f, 2),
                        constr_shadeTriangle(belowPrev, belowNext, curPrev, f, 1), seg);
      }
      if ((f | fa) & CELL_BORDERS) {
        ovc13_drawCellBorder(pixX, pixY, (fa >> 14) & 3, (f >> 14) & 3, seg);
      }
    }
  }
  ovc13_drawPanelLeaders();

  cursorX = (GfxRndSeed - PanelGridX) * 2 + 0xea;
  cursorY = (GfxRndSeed2 - PanelGridY) * 3 + 8;
  driver_fillSpan(cursorX, cursorX + 9, cursorY, COL_CURSOR, &BlitRects[3]);
  driver_fillSpan(cursorX, cursorX + 9, cursorY + 4, COL_CURSOR, &BlitRects[3]);
  ovc07_clipFillRect(cursorX, cursorY, cursorX, cursorY + 4, COL_CURSOR, &BlitRects[3]);
  ovc07_clipFillRect(cursorX + 9, cursorY, cursorX + 9, cursorY + 4, COL_CURSOR, &BlitRects[3]);
  ovc13_drawPanelEntities();
}


/* 3d16:0c22 */

/* Draw map window cell (x, y) from the bounds-checked map accessors (used for the last
   column, whose right neighbour may lie outside the map). */
void ovc13_drawWindowCell(int x, int y)
{
  int c01;
  int c11;
  int c00;
  int c10;
  unsigned char colour;
  unsigned char flags;
  int pixX;
  int pixY;

  pixY = y * 3 + 7;
  pixX = x * 2 + 12;
  c01 = ovc13_cellAt(x, y + 1);
  c00 = ovc13_cellAt(x, y);
  c11 = ovc13_cellAt(x + 1, y + 1);
  c10 = ovc13_cellAt(x + 1, y);
  flags = ovc13_cellFlagsAt(x, y);
  if (flags & CELL_TRIANGLES) {
    colour = constr_shadeTriangle(c00, c10, c01, flags, 1);
    driver_fillSpan(pixX, pixX + 1, pixY, colour, &BlitRects[0]);
    driver_fillSpan(pixX, pixX, pixY + 1, colour, &BlitRects[0]);
    colour = constr_shadeTriangle(c01, c11, c10, flags, 2);
    driver_fillSpan(pixX + 1, pixX + 1, pixY + 1, colour, &BlitRects[0]);
    driver_fillSpan(pixX, pixX + 1, pixY + 2, colour, &BlitRects[0]);
  } else {
    colour = constr_shadeTriangle(c00, c10, c11, flags, 2);
    driver_fillSpan(pixX, pixX + 1, pixY, colour, &BlitRects[0]);
    driver_fillSpan(pixX + 1, pixX + 1, pixY + 1, colour, &BlitRects[0]);
    colour = constr_shadeTriangle(c01, c11, c00, flags, 1);
    driver_fillSpan(pixX, pixX, pixY + 1, colour, &BlitRects[0]);
    driver_fillSpan(pixX, pixX + 1, pixY + 2, colour, &BlitRects[0]);
  }
}


/* 3d16:0e03 */

/* Draw the visible entities in the map window. */
void ovc13_drawWindowEntities(void)
{
  unsigned char colour;
  int row;
  int x;
  int pixY;
  int gindex;
  unsigned i;
  int pixX;

  if (unitTypeFilter != FILTER_NONE) {
    ovc13_drawWindowEntitiesFiltered();
  } else {
    for (i = 0; i < EntityCount; i++) {
      x = Entities[i].base.x;
      row = Entities[i].base.y + 1;
      gindex = Entities[i].base.gindex;
      if ((ENT_ENGAGED(&Entities[i].base) != 0 || !AgntGs[gindex].ai || DebugVerbose != 0
           || (GMapFlags[row - 1][x] & CELL_EXPLORED))
          && x >= MapOriginX && x <= MapOriginX + WIN_COLS - 1u
          && row >= MapOriginY && row <= MapOriginY + WIN_ROWS - 1u) {
        pixY = (row - MapOriginY) * 3 + 8 - 1u;
        pixX = (x - MapOriginX) * 2 + 13 - 1u;
        colour = ovc13_readPixel(pixX, pixY, &BlitRects[0]);
        if (ENT_ENGAGED(&Entities[i].base) != 0) {
          colour = COL_ENGAGED;
        } else if (ENT_STATUS(&Entities[i].base) & 1) {
          colour = COL_STATUS;
        } else if (ENT_ORDERS(&Entities[i].base) & 1) {
          colour = COL_ALERT;
        } else if (colour != COL_ENGAGED && colour != COL_ALERT && colour != COL_STATUS) {
          if (AgntGs[Entities[i].base.gindex].ai != 0) {
            colour = COL_ENEMY;
          } else {
            colour = COL_OWN;
          }
        }
        driver_fillSpan(pixX, pixX, pixY, colour, &BlitRects[0]);
        driver_fillSpan(pixX + 1, pixX + 1, pixY, COL_SHADOW, &BlitRects[0]);
      }
    }
  }
}


/* 3d16:1045 */

/* 1 when entity `i` passes unitTypeFilter (a level range) and partyFilter (FILTER_NONE: the
   player's own units). */
char ovc13_entityPassesFilter(int i)
{
  int gindex;

  if (unitTypeFilter != FILTER_ANY_LEVEL
      && (LevelRangeMin[unitTypeFilter] > Entities[i].base.level
          || LevelRangeMax[unitTypeFilter] < Entities[i].base.level)) {
    return 0;
  }
  if (partyFilter == FILTER_NONE) {
    gindex = Entities[i].base.gindex;
    if (!AgntGs[gindex].ai) {
      return 1;
    } else {
      return 0;
    }
  } else if (ENT_PARTY(&Entities[i].base) == partyFilter) {
    return 1;
  }
  return 0;
}


/* 3d16:113d */

/* ovc13_drawWindowEntities with the filters applied.  As in ovc13_drawPanelEntitiesFiltered,
   gindex is never set here; kept as in the original. */
void ovc13_drawWindowEntitiesFiltered(void)
{
  unsigned char colour;
  int row;
  int x;
  int pixY;
  int gindex;
  unsigned i;
  int pixX;

  for (i = 0; i < EntityCount; i++) {
    x = Entities[i].base.x;
    row = Entities[i].base.y + 1;
    if ((ENT_ENGAGED(&Entities[i].base) != 0 || !AgntGs[gindex].ai || DebugVerbose != 0
         || (GMapFlags[row - 1][x] & CELL_EXPLORED))
        && ovc13_entityPassesFilter(i)
        && x >= MapOriginX && x <= MapOriginX + WIN_COLS - 1u
        && row >= MapOriginY && row <= MapOriginY + WIN_ROWS - 1u) {
      pixY = (row - MapOriginY) * 3 + 8 - 1u;
      pixX = (x - MapOriginX) * 2 + 13 - 1u;
      colour = ovc13_readPixel(pixX, pixY, &BlitRects[0]);
      if (ENT_ENGAGED(&Entities[i].base) != 0) {
        colour = COL_ENGAGED;
      } else if (ENT_STATUS(&Entities[i].base) & 1) {
        colour = COL_STATUS;
      } else if (ENT_ORDERS(&Entities[i].base) & 1) {
        colour = COL_ALERT;
      } else if (colour != COL_ENGAGED && colour != COL_ALERT && colour != COL_STATUS) {
        if (AgntGs[Entities[i].base.gindex].ai != 0) {
          colour = COL_ENEMY;
        } else {
          colour = COL_OWN;
        }
      }
      driver_fillSpan(pixX, pixX, pixY, colour, &BlitRects[0]);
      driver_fillSpan(pixX + 1, pixX + 1, pixY, COL_SHADOW, &BlitRects[0]);
    }
  }
}


/* 3d16:135d */

/* Unless something is highlighted, draw the visible leaders in the map window; the player's
   leader gets a wider bar. */
void ovc13_drawWindowLeaders(void)
{
  unsigned char leader;
  int y;
  int x;
  unsigned char selected;
  int pixX;
  int pixY;

  if (Highlight1 == HIGHLIGHT_NONE) {
    selected = manage_findFirstLeader();
    for (leader = 0; leader < GLeaderCount; leader++) {
      if (GLeaderSheets[leader]->active != 0) {
        x = GLeaderSheets[leader]->x;
        y = GLeaderSheets[leader]->y;
        if ((!GLeaderSheets[leader]->faction || DebugVerbose != 0
             || (GMapFlags[y][x] & CELL_EXPLORED))
            && x >= MapOriginX && x <= MapOriginX + WIN_COLS - 1u
            && y >= MapOriginY && y <= MapOriginY + WIN_ROWS - 1u) {
          pixY = (y - MapOriginY) * 3 + 8 - 1u - 1u + 3u;
          pixX = (x - MapOriginX) * 2 + 13 - 1u - 2u;
          if (selected == leader) {
            driver_fillSpan(pixX - 2, pixX + 5, pixY, COL_MARKER, &BlitRects[0]);
            driver_fillSpan(pixX - 2, pixX + 5, pixY + 1, COL_MARKER, &BlitRects[0]);
            driver_fillSpan(pixX - 2, pixX + 5, pixY + 2, COL_MARKER, &BlitRects[0]);
          } else {
            driver_fillSpan(pixX, pixX + 3, pixY, COL_MARKER, &BlitRects[0]);
            driver_fillSpan(pixX, pixX + 3, pixY + 1, COL_MARKER, &BlitRects[0]);
            driver_fillSpan(pixX, pixX + 3, pixY + 2, COL_MARKER, &BlitRects[0]);
          }
        }
      }
    }
  }
}


/* 3d16:1558 */

/* Redraw the map window around the view centre: terrain, leaders or highlighted buildings,
   the view cursor, the entities and (outside the game) the centre coordinates. */
void ovc13_drawTerrainPanel(void)
{
  unsigned savedSeg;
  char far *below;
  char far *cur;
  unsigned far *flags;
  unsigned far *above;
  int row;
  int pixY;
  int belowPrev;
  int belowNext;
  int curPrev;
  int curNext;
  unsigned seg;
  int cursorX;
  int cursorY;
  unsigned f;
  unsigned fa;
  char text[80];
  int pixX;
  int col;

  MapOriginX = GfxRndSeed - 53;
  MapOriginY = GfxRndSeed2 - 24;
  if (MapOriginX < 0) {
    MapOriginX = 0;
  }
  if (MapOriginY < 0) {
    MapOriginY = 0;
  }
  if (MapOriginX + WIN_COLS - 1u > MAP_W - 2) {
    MapOriginX = MAP_W - 1 - WIN_COLS;
  }
  if (MapOriginY + WIN_ROWS - 1u > MAP_H - 2) {
    MapOriginY = MAP_H - 1 - WIN_ROWS;
  }
  seg = BlitRects[0].seg;
  pixY = 7;
  for (row = 0; row < WIN_ROWS; row++, pixY += 3) {
    pixX = 12;
    below = (char far *)&GMapCells[MapOriginY + row][MapOriginX] + MAP_W;    /* the row below */
    cur = (char far *)&GMapCells[MapOriginY + row][MapOriginX];
    flags = (unsigned far *)&GMapFlags[MapOriginY + row][MapOriginX];
    if (MapOriginY + row > 0) {
      above = (unsigned far *)&GMapFlags[MapOriginY + row][MapOriginX] - MAP_W;   /* the row above */
    } else {
      above = flags;
    }
    belowNext = *below++;
    curNext = *cur++;
    for (col = 0; col < WIN_COLS - 1; col++, pixX += 2) {
      belowPrev = belowNext;
      curPrev = curNext;
      belowNext = *below++;
      curNext = *cur++;
      f = *flags++;
      fa = *above++;
      if (f & CELL_TRIANGLES) {
        driver_compute3(pixX, pixY, constr_shadeTriangle(curPrev, curNext, belowPrev, f, 1),
                        constr_shadeTriangle(belowPrev, belowNext, curNext, f, 2), seg);
      } else {
        driver_compute4(pixX, pixY, constr_shadeTriangle(curPrev, curNext, belowNext, f, 2),
                        constr_shadeTriangle(belowPrev, belowNext, curPrev, f, 1), seg);
      }
      if ((f | fa) & CELL_BORDERS) {
        ovc13_drawCellBorder(pixX, pixY, (fa >> 14) & 3, (f >> 14) & 3, seg);
      }
    }
    ovc13_drawWindowCell(WIN_COLS - 1, row);
  }
  ovc13_drawWindowLeaders();
  ovc13_drawHighlightedUnits();

  cursorX = (GfxRndSeed - MapOriginX) * 2 + 12 - 5;
  cursorY = (GfxRndSeed2 - MapOriginY) * 3 + 7 - 1 + 2;
  driver_fillSpan(cursorX, cursorX + 9, cursorY, COL_CURSOR, &BlitRects[0]);
  driver_fillSpan(cursorX, cursorX + 9, cursorY + 4, COL_CURSOR, &BlitRects[0]);
  ovc07_clipFillRect(cursorX, cursorY, cursorX, cursorY + 4, COL_CURSOR, &BlitRects[0]);
  ovc07_clipFillRect(cursorX + 9, cursorY, cursorX + 9, cursorY + 4, COL_CURSOR, &BlitRects[0]);
  ovc13_drawWindowEntities();

  savedSeg = TextBlitDstSeg;
  TextBlitDstSeg = BlitRects[0].seg;
  TextBlitX = 0xb6;
  TextBlitY = 10;
  if (!GameRunning) {
    blitText(stsprintf(text, "(%d, %d)", alignUp4(GfxRndSeed), GfxRndSeed2), FAR_PTR(Font02),
             0x13f, COL_CURSOR);
  }
  TextBlitDstSeg = savedSeg;
}


/* 3d16:1945 */

/* Centre the view on the map window pixel (x, y) (x snapped to a multiple of 4) and redraw the
   game screen; nothing happens when the centre does not change, unless `force`. */
void ovc13_setGridOriginWindow(int x, int y, unsigned char force)
{
  y = (y + -2) / 3;
  x = (MapOriginX + x + 2) & ~3;
  y += MapOriginY;
  if (y < 0) {
    y = 0;
  }
  if (x < 4) {
    x = 4;
  }
  if (x + 3 >= MAP_W) {
    x = MAP_W - 4;
  }
  if (y > MAP_H - 3) {
    y = MAP_H - 3;
  }
  if (!force && GfxRndSeed == x && GfxRndSeed2 == y) {
    return;
  }
  blitLoadRleGfx(FAR_PTR(FontHandle), MK_FP(SCREEN_SEG, 156 * SCREEN_W + 29));
  attact_refreshAgentState();
  GfxRndSeed = x;
  GfxRndSeed2 = y;
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(1);
}


/* 3d16:1a01 */

/* Centre the view on the overview panel pixel (x, y), as ovc13_setGridOriginWindow. */
void ovc13_setGridOrigin(int x, int y, unsigned char force)
{
  y = (y + -2) / 3;
  x = (PanelGridX + x + 2) & ~3;
  y += PanelGridY;
  if (y < 0) {
    y = 0;
  }
  if (x < 4) {
    x = 4;
  }
  if (x + 3 >= MAP_W) {
    x = MAP_W - 4;
  }
  if (y > MAP_H - 3) {
    y = MAP_H - 3;
  }
  if (!force && GfxRndSeed == x && GfxRndSeed2 == y) {
    return;
  }
  blitLoadRleGfx(FAR_PTR(FontHandle), MK_FP(SCREEN_SEG, 156 * SCREEN_W + 29));
  attact_refreshAgentState();
  GfxRndSeed = x;
  GfxRndSeed2 = y;
  AgntFlag1 = 0;
  ovc41_redrawGameScreen(1);
}


/* 3d16:1abd */

/* Redraw the overview panel off screen (in GSavedBlitSeg) and copy it to the screen. */
void ovc13_redrawPanelCells(void)
{
  char mouseHidden;

  BlitRects[3].seg = GSavedBlitSeg;
  if (!MiceNeedsUpdate) {
    miceRestoreArea(&BlitRects[3]);
    mouseHidden = 1;
  } else {
    mouseHidden = 0;
  }
  ovc13_drawCells();
  if (mouseHidden) {
    miceBlitRect(&BlitRects[3]);
  }
  blitRect(&BlitRects[3]);
  if (mouseHidden) {
    miceUpdate();
  }
  BlitRects[3].seg = SCREEN_SEG;
}


/* 3d16:1b3b */

/* Mark the player's buildings of the highlighted kind (Highlight1: a building unit type, or
   HIGHLIGHT_DAMAGED) and party (highlight1Extra, 0xff any) in the map window. */
void ovc13_drawHighlightedUnits(void)
{
  unsigned char owner;
  unsigned char bldType;
  int y;
  int x;
  int pixY;
  int width;
  unsigned i;
  int pixX;

  if (Highlight1 == HIGHLIGHT_NONE) {
    return;
  }
  for (i = FIRST_BUILDING_UNIT; i < GUnitCount; i++) {
    owner = GUnits[i].unitType;
    if (owner == NO_LEADER) {
      continue;
    }
    if (!GLeaderSheets[owner]->faction) {
      if (GUnits[i].unitType == highlight1Extra || highlight1Extra == 0xff) {
        x = GUnits[i].x;
        y = GUnits[i].y;
        bldType = GUnits[i].bldType;
        if (((Highlight1 == HIGHLIGHT_DAMAGED && GUnits[i].level < 8)
             || BuildingTypes[bldType].unitType == Highlight1)
            && x >= MapOriginX && x <= MapOriginX + WIN_COLS - 1u
            && y >= MapOriginY && y <= MapOriginY + WIN_ROWS - 1u) {
          pixY = (y - MapOriginY) * 3 + 8 - 1u - 1u + 3u;
          pixX = (x - MapOriginX) * 2 + 13 - 1u - 2u + 2u;
          width = BuildingTypes[bldType].size * 2 - 1;
          driver_fillSpan(pixX, pixX + width, pixY, COL_MARKER, &BlitRects[0]);
          driver_fillSpan(pixX, pixX + width, pixY + 1, COL_MARKER, &BlitRects[0]);
          driver_fillSpan(pixX, pixX + width, pixY + 2, COL_MARKER, &BlitRects[0]);
        }
      }
    }
  }
}
