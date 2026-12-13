/*
 * ovc09_init.c - game start-up and the per-game reset.
 * original: 3381:0000 - 3381:3127 (31 functions)
 *
 * init_game brings the program up: the overlay manager's EMS/extended-memory caches, the
 * working directory and GAME.CFG, the stash (STRONG.DAT, copied to XMS/EMS), the drivers, the
 * UI graphics and the big game buffers.  init_resetGameState starts a new game: it clears the
 * game state and builds a random map (init_generateMap): a height field in GMapCells, rivers
 * carved through it (init_carveRivers) and scattered vegetation/rocks in GUnitGrid.
 *
 * The map is MAP_COLS x MAP_ROWS height samples.  Map cell (x, y) is the square between the
 * samples (x, y) .. (x+1, y+1); its GMapFlags word says how the square is split into two
 * triangles (MAPF_FLIPPED), which of the two triangles lie at water level (MAPF_WATER1/2) and,
 * from bit 4 up, which of the four directions lead out of it.
 */
#include "recovered.h"

#define MAP_COLS        148             /* height samples per row */
#define MAP_ROWS        60              /* rows of height samples */
#define MAX_UNITS       1200            /* records in GUnits */
#define FIRST_FREE_UNIT 0xF8            /* GUnits[0 .. 0xF7] are the building-type templates */

#define MAPF_WATER1     0x01            /* first triangle of the cell is under water */
#define MAPF_WATER2     0x02            /* second triangle of the cell is under water */
#define MAPF_FLIPPED    0x04            /* the cell is split along its other diagonal */
#define MAPF_EXIT(dir)  (0x10u << (dir)) /* the cell can be left in direction dir */

#define DIR_NONE        0xFF            /* no direction (directions are 0 N, 1 E, 2 S, 3 W) */

#define MAX_MAP_SQUARES 432             /* mapSquare* entries */
#define MAX_BAND_SQUARES 36             /* Square* entries */

#define GAME_CFG        "%sgame.cfg"

/* A far_t global, or an ofs/seg word pair, read as the far pointer it holds. */
#define FAR_PTR(type, var) (*(type far * far *)&(var))


/* 3381:0000 */

/* Draw the main menu backdrop. */
void init_drawMenuScreen(void)
{
  blitLoadRleGfx(FAR_PTR(cte_t, fullScreenGfxOfs), MK_FP(0xA000, 0));
  blitLoadRleGfx(FAR_PTR(cte_t, GMenuGfxOfs), MK_FP(0xA000, 7 * 320 + 239));
  blitGfxRect(FAR_PTR(cte_t, nwpanel2Cut1Ofs), 0, 0, &BlitRects[1], 0x10, 0);
  if (!GameRunning) {
    blitLoadRleGfx(FAR_PTR(cte_t, panel01Cut3Ofs), MK_FP(0xA000, 157 * 320 + 221));
    mapViewActive = 0;
  }
}


/* 3381:009a */

/* The directory part of `path` (up to and including its last backslash) followed by `name`,
   in the shared static buffer. */
char far *append_name_to_path(char far *path, char far *name)
{
  int len;

  strcpy(GStaticBuffer, path);
  for (len = strlen(GStaticBuffer); len > 0 && GStaticBuffer[len - 1] != '\\'; len--)
    ;
  GStaticBuffer[len] = '\0';
  strcat(GStaticBuffer, name);
  return GStaticBuffer;
}


/* 3381:00fe */

/* Drop a trailing backslash, except from a root such as "C:\". */
char far *path_strip_tail_slash(char far *s)
{
  int len;

  len = strlen(s);
  if (len > 3 && s[len - 1] == '\\') {
    s[len - 1] = '\0';
  }
  return s;
}


/* 3381:0132 */

char far *ensure_tail_slash(char far *s)
{
  int len;

  len = strlen(s);
  if (len == 0 || s[len - 1] != '\\') {
    s[len] = '\\';
    s[len + 1] = '\0';
  }
  return s;
}


/* 3381:016c */

/* chdir() does not change the drive, so select the drive of a "X:..." path as well. */
void chpath(char far *path)
{
  char drive;

  if (chdir(path) == 0) {
    drive = toupper(path[0]);
    if (path[1] == ':' && drive >= 'A' && drive <= 'Z') {
      setdisk(toupper(drive) - 'A');
    }
  }
}


/* 3381:01c8 */

/* Remember the start-up directory, derive the save directory from it and change to the
   directory of the executable. */
void init_paths(void)
{
  getcwd(GOriginalDir, sizeof(GOriginalDir));
  strcpy(GWorkDir, GOriginalDir);
  ensure_tail_slash(GWorkDir);
  strcat(GWorkDir, "strong.sav\\");
  chpath(path_strip_tail_slash(append_name_to_path(FAR_PTR(char, GGameExe), "")));
}


/* 3381:023c */

void init_cfg_mice(void)
{
  CFG_Mice = 1;
}


/* 3381:024d */

/* Read GAME.CFG (sound effects, music, IRQ and mouse settings, one character per line).  A file
   without a valid mouse line is rewritten with the default. */
void init_cfg(void)
{
  char c;
  char mice;
  char crlf[2] = { '\r', '\n' };
  char needWrite;
  char writeFailed;
  char path[80];
  int fd;
  int out;

  needWrite = 0;
  fd = open_wait_unlock_and_disk(stsprintf(path, GAME_CFG, GWorkDir));
  if (fd < 0) {
    stExit(0x80);
  }

  c = read_cfg(fd);
  if (!c) {
    stExit(0x80);
  }
  if (c >= '1' && c <= '9') {
    CFG_Sfx = c;
  } else if (c >= 'A' && c <= 'B') {
    CFG_Sfx = c;
  } else if (c >= 'a' && c <= 'b') {
    CFG_Sfx = toupper(c);
  } else {
    stExit(0x80);
  }

  c = read_cfg(fd);
  if (!c) {
    stExit(0x80);
  }
  if (c >= '1' && c <= '9') {
    CFG_Mus = c;
  } else if (c >= 'A' && c <= 'B') {
    CFG_Mus = c;
  } else if (c >= 'a' && c <= 'b') {
    CFG_Mus = toupper(c);
  } else {
    stExit(0x80);
  }

  c = read_cfg(fd);
  if (!c) {
    stExit(0x80);
  }
  if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F')) {
    CFG_Irq = c;
  } else {
    stExit(0x80);
  }

  mice = read_cfg(fd);
  if (mice >= '1' && mice <= '2') {
    if (mice == '1') {
      CFG_Mice = 1;
    } else {
      CFG_Mice = 0;
    }
  } else {
    init_cfg_mice();
    needWrite = 1;
    mice = '2';
    if (CFG_Mice != 0) {
      mice = '1';
    }
  }
  close(fd);

  if (needWrite) {
    out = creat_wait_unlock_and_disk(stsprintf(path, GAME_CFG, GWorkDir));
    if (out < 0) {
      stExit(0x83);
    }
    /* The original assigns (rather than ORs) the result of the music and IRQ writes, so a
       failure before them is forgotten. */
    writeFailed = write(out, &CFG_Sfx, 1) != 1;
    writeFailed |= write(out, crlf, 2) != 2;
    writeFailed = write(out, &CFG_Mus, 1) != 1;
    writeFailed |= write(out, crlf, 2) != 2;
    writeFailed = write(out, &CFG_Irq, 1) != 1;
    writeFailed |= write(out, crlf, 2) != 2;
    writeFailed |= write(out, &mice, 1) != 1;
    writeFailed |= write(out, crlf, 2) != 2;
    writeFailed |= close(out);
    if (writeFailed) {
      stExit(0x80);
    }
    clrscr();
  }
}


/* 3381:0579 */

void init_game(void)
{
  _OvrInitExt(0, 0);
  _OvrInitEms(0, 0, 0);
  init_base();
  init_paths();
  init_cfg();
  clrscr();
  srand8(*FAR_PTR(unsigned long, BDA_DailyTimeCounter));
  stshAlloc(0xFA0F);
  if (strcmp(FAR_PTR(char, GExeArg), "debug") == 0) {
    GDebug = 1;
  }
  if (strcmp(FAR_PTR(char, GExeArg), "grab") == 0) {
    GDebug = 1;
    init_assets(1);
  } else {
    init_assets(0);
  }
  stshInit();
  StshStrongDatHnd = stshOpen(0);
  sfxInit();
  musInit();
  gfxInitRand();
  miceInit();
  biosVideoCall(0x13);
  init_grayscale_palette();
  init_ui_gfxes();
  init_buffers();
  clean_ring_buffer();
  heapInit();
  play_sfx(0x53, 0);
}


/* 3381:0693 */

/* Recompute the water bits of every map cell from its corner heights. */
void init_rebuildMapFlags(void)
{
  int row;
  int col;

  for (row = 0; row < MAP_ROWS - 1; row++) {
    for (col = 0; col < MAP_COLS - 1; col++) {
      if (GMapFlags[row][col] & MAPF_FLIPPED) {
        if (!GMapCells[row + 1][col] && !GMapCells[row][col + 1] && !GMapCells[row][col]) {
          GMapFlags[row][col] |= MAPF_WATER1;
        }
        if (!GMapCells[row + 1][col] && !GMapCells[row][col + 1] && !GMapCells[row + 1][col + 1]) {
          GMapFlags[row][col] |= MAPF_WATER2;
        }
      } else {
        if (!GMapCells[row][col] && !GMapCells[row + 1][col + 1] && !GMapCells[row + 1][col]) {
          GMapFlags[row][col] |= MAPF_WATER1;
        }
        if (!GMapCells[row][col] && !GMapCells[row + 1][col + 1] && !GMapCells[row][col + 1]) {
          GMapFlags[row][col] |= MAPF_WATER2;
        }
      }
    }
  }
}


/* 3381:08dc */

/* Build a random map: the height field, rivers, then trees and rocks in GUnitGrid. */
void init_generateMap(void)
{
  unsigned char bldType;
  int unitIdx;
  int pick;
  int trend;
  int height;
  int spread;
  signed char slope;
  signed char drift[MAP_COLS];  /* per-column sideways drift of the previous row (-1..1) */
  int row;
  int col;

  slope = 0;
  for (col = 0; col < MAP_COLS; col++) {
    if (!randBelow(10)) {
      slope = randBelow(2) * 2 + slope - 1;
      if (slope < -1) {
        slope = -1;
      }
      if (slope > 1) {
        slope = 1;
      }
    }
    if (col == 0 || col == MAP_COLS - 1) {
      slope = 0;
    }
    drift[col] = slope;
  }

  height = 0;
  trend = 0;
  _fsetmem(GUnitGrid, MAP_COLS * MAP_ROWS * 2, 0);
  _fsetmem(GMapFlags, MAP_COLS * MAP_ROWS * 2, 0);

  /* The height field, a random walk along each row (even rows left to right, odd rows right to
     left), averaged with the previous row. */
  for (row = 0; row < MAP_ROWS; row++) {
    if ((row & 1) == 0) {
      for (col = 0; col < MAP_COLS; col++) {
        height = 0;
        if (col != 0) {
          height = GMapCells[row][col - 1];
        }
        if (row != 0) {
          height += GMapCells[row - 1][col + drift[col]];
        }
        height = height >> 1;
        if (col != 0 && drift[col - 1] != drift[col]) {
          pick = randBelow(8);
          if (pick == 1) {
            drift[col] = drift[col - 1];
          } else if (pick == 2) {
            drift[col - 1] = drift[col];
          }
        }
        if (!randBelow(16)) {
          if (col != 0) {
            slope = drift[col - 1];
            slope = randBelow(2) * 2 + slope - 1;
            if (slope < -1) {
              slope = -1;
            }
            if (slope > 1) {
              slope = 1;
            }
            drift[col] = slope;
          }
          if (height > 0x55) {
            trend = randBelow(17) - 8;
          } else if (height > 0x40) {
            trend = randBelow(8) - 4;
          } else if (height > 0x2A) {
            trend = randBelow(11) - 5;
          } else if (height > 0x15) {
            trend = randBelow(16) - 8;
          } else if (height > 0) {
            trend = randBelow(8) - 5;
          } else {
            trend = randBelow(9) - 2;
          }
        }
        if (height > 0x55) {
          spread = 9;
        } else if (height > 0x40) {
          spread = 19;
        } else if (height > 0x2A) {
          spread = 5;
        } else if (height > 0x15) {
          spread = 15;
        } else if (height > 0) {
          spread = 5;
        } else {
          spread = 11;
        }
        height += randBelow(spread) - (spread >> 1) + trend + 1;
        if (height < -35) {
          height = -35;
          trend = abs(trend);
        }
        if (height > 127) {
          height = 127;
          trend = -abs(trend);
        }
        GMapCells[row][col] = height;
      }
    } else {
      for (col = MAP_COLS - 1; col >= 0; col--) {
        height = 0;
        if (col != MAP_COLS - 1) {
          height = GMapCells[row][col + 1];
        }
        if (row != 0) {
          height += GMapCells[row - 1][col + drift[col]];
        }
        height = height >> 1;
        if (col != MAP_COLS - 1 && drift[col + 1] != drift[col]) {
          pick = randBelow(16);
          if (pick == 1) {
            drift[col] = drift[col + 1];
          } else if (pick == 2) {
            drift[col + 1] = drift[col];
          }
        }
        if (!randBelow(16)) {
          if (col != MAP_COLS - 1) {
            slope = drift[col + 1];
            slope = randBelow(2) * 2 + slope - 1;
            if (slope < -1) {
              slope = -1;
            }
            if (slope > 1) {
              slope = 1;
            }
            drift[col] = slope;
          }
          if (height > 0x55) {
            trend = randBelow(17) - 8;
          } else if (height > 0x40) {
            trend = randBelow(8) - 4;
          } else if (height > 0x2A) {
            trend = randBelow(11) - 5;
          } else if (height > 0x15) {
            trend = randBelow(16) - 8;
          } else if (height > 0) {
            trend = randBelow(8) - 5;
          } else {
            trend = randBelow(9) - 2;
          }
        }
        if (height > 0x55) {
          spread = 9;
        } else if (height > 0x40) {
          spread = 19;
        } else if (height > 0x2A) {
          spread = 5;
        } else if (height > 0x15) {
          spread = 15;
        } else if (height > 0) {
          spread = 5;
        } else {
          spread = 11;
        }
        height += randBelow(spread) - (spread >> 1) + trend + 1;
        if (height < -127) {
          height = -127;
          trend = abs(trend);
        }
        if (height > 127) {
          height = 127;
          trend = -abs(trend);
        }
        GMapCells[row][col] = height;
      }
    }
  }

  /* Sea level is 0.  Split each cell along the diagonal with the smaller height difference.
     (The row test never fails, so the last row reads one row past the height field.) */
  for (row = 0; row < MAP_ROWS; row++) {
    for (col = 0; col < MAP_COLS; col++) {
      if (GMapCells[row][col] < 0) {
        GMapCells[row][col] = 0;
      }
      if (col != MAP_COLS - 1 && row != MAP_ROWS) {
        if (abs(GMapCells[row + 1][col] - GMapCells[row][col + 1]) <
            abs(GMapCells[row][col] - GMapCells[row + 1][col + 1])) {
          GMapFlags[row][col] |= MAPF_FLIPPED;
        }
      }
    }
  }

  init_rebuildMapFlags();
  init_carveRivers();
  init_rebuildMapFlags();

  /* Trees (0x3D..0x42) and rocks (0x67..0x6F) on dry land, by height band.  The third corner
     test repeats the second one in the original. */
  for (row = 0; row < MAP_ROWS - 1; row++) {
    for (col = 0; col < MAP_COLS - 1; col++) {
      if (GMapCells[row][col] != 0 && GMapCells[row][col + 1] != 0 &&
          GMapCells[row + 1][col] != 0 && GMapCells[row + 1][col] != 0 &&
          !init_getMapFlags(col, row)) {
        height = GMapCells[row][col];
        if (height > 0x6A) {
          switch (randBelow(4)) {
          case 2:
          case 3:
            if ((unsigned char)constr_checkPlacement(col, row)) {
              GUnitGrid[col][row] = randBelow(9) + 0x67;
            }
            break;
          }
        } else if (height > 0x55) {
          switch (randBelow(4)) {
          case 1:
            if ((unsigned char)constr_checkPlacement(col, row)) {
              if (!randBelow(2)) {
                GUnitGrid[col][row] = randBelow(6) + 0x3D;
              } else {
                GUnitGrid[col][row] = randBelow(9) + 0x67;
              }
            }
            break;
          case 3:
            if ((unsigned char)constr_checkPlacement(col, row)) {
              GUnitGrid[col][row] = randBelow(9) + 0x67;
            }
            break;
          }
        } else if (height > 0x3F) {
          switch (randBelow(4)) {
          case 3:
            if ((unsigned char)constr_checkPlacement(col, row) && randBelow(2)) {
              GUnitGrid[col][row] = randBelow(9) + 0x67;
            }
            break;
          }
        } else if (height > 0x2A) {
          switch (randBelow(4)) {
          case 1:
            GUnitGrid[col][row] = randBelow(6) + 0x3D;
            break;
          case 3:
            if ((unsigned char)constr_checkPlacement(col, row)) {
              GUnitGrid[col][row] = randBelow(9) + 0x67;
            }
            break;
          }
        } else if (height > 0x15) {
          switch (randBelow(4)) {
          case 0:
          case 1:
          case 2:
          case 3:
            GUnitGrid[col][row] = randBelow(6) + 0x3D;
            break;
          }
        } else {
          switch (randBelow(4)) {
          case 2:
            GUnitGrid[col][row] = randBelow(6) + 0x3D;
            break;
          case 3:
            if ((unsigned char)constr_checkPlacement(col, row) && !randBelow(2)) {
              GUnitGrid[col][row] = randBelow(9) + 0x67;
            }
            break;
          }
        }
      }
    }
  }

  /* In a dry hollow (no corner higher than its neighbours) next to a small object, put a
     0x92..0x96 feature in the cell to the left and clear this one. */
  for (row = 1; row < MAP_ROWS - 2; row++) {
    for (col = 1; col < MAP_COLS - 2; col++) {
      if (!randBelow(2) &&
          GMapCells[row][col - 1] != 0 && GMapCells[row + 1][col - 1] != 0 &&
          GMapCells[row][col] != 0 && GMapCells[row + 1][col] != 0 &&
          GMapCells[row][col + 1] != 0 && GMapCells[row + 1][col + 1] != 0 &&
          GMapCells[row][col] <= GMapCells[row][col + 1] &&
          GMapCells[row][col] <= GMapCells[row][col - 1] &&
          GMapCells[row][col] <= GMapCells[row - 1][col] &&
          GMapCells[row][col + 1] <= GMapCells[row - 1][col + 1] &&
          GMapCells[row][col] <= GMapCells[row + 1][col] &&
          GMapCells[row][col + 1] <= GMapCells[row + 1][col + 1] &&
          !init_getMapFlags(col, row) && !init_getMapFlags(col - 1, row) &&
          (unsigned char)constr_placementQuality(col, row) == 2) {
        unitIdx = GUnitGrid[col - 2][row];
        bldType = GUnits[unitIdx].bldType;
        if (BuildingTypes[bldType].size < 2 &&
            (unsigned char)constr_placementQuality(col, row) < 3) {
          GUnitGrid[col - 1][row] = randBelow(5) + 0x92;
          GUnitGrid[col][row] = 0;
        }
      }
    }
  }

  init_rebuildAllDirectionFlags();
}


/* 3381:1697 */

/* Reset the building-type template records GUnits[0 .. FIRST_FREE_UNIT-1]. */
void init_initGUnits(void)
{
  int i;

  for (i = 0; i < FIRST_FREE_UNIT; i++) {
    GUnits[i].bldType = i;
    GUnits[i].level = 0xFF;
    GUnits[i].unitType = 0xFF;
  }
}


/* 3381:16ef */

void init_buffers(void)
{
  GUnits = stshAlloc((unsigned long)MAX_UNITS * sizeof(unit_t));
  _fsetmem(GUnits, MAX_UNITS * sizeof(unit_t), 0);
  init_initGUnits();
  GUnitCount = FIRST_FREE_UNIT;
  GUnitGrid = stshAlloc(MAP_COLS * MAP_ROWS * 2);
  GMapFlags = stshAlloc(MAP_COLS * MAP_ROWS * 2);
  GMapCells = stshAlloc(MAP_COLS * MAP_ROWS);
  Entities = stshAlloc(33000);
  FillGrid = stshAlloc(0x6541);
  init_computeMaxSquares();
  GLeaderCount = 0;
  GWantsExit2 = 0;
  mapViewActive = 0xFF;
}


/* 3381:17e8 */

/* Lay out the screen squares of the map view (nine perspective rows, mapSquare*) and of the
   three-row band view (Square*).  Row r is scale[r] wide and scale[r + 1] high; each row is
   walked out from the centre column in both directions until it leaves the view. */
void init_computeMaxSquares(void)
{
  int width;
  int height;
  int leftX;
  int upLeftX;
  int upTopY;
  int colMin;
  char row;
  int halfH;
  int halfW;
  unsigned char scale[10] = { 0x10, 0x0C, 0x06, 0x04, 0x02, 0x01, 0x01, 0x01, 0x01, 0x01 };
  int topY;
  int col;

  GMaxSquare = 0;
  for (row = 8; row >= 0; row--) {
    rowMapSquareFirst[row] = GMaxSquare;
    width = scale[row] * 48 / 16;
    height = scale[row + 1] * 48 / 16;
    ScreenOriginX[row] = bandOrigin[row + 1] + scale[row + 1] * 56 / 16;
    ScreenOriginY[row] = bandOrigin[row] + scale[row] * 56 / 16;
    halfW = scale[row] * 39 / 16;
    halfH = scale[row + 1] * 39 / 16;

    upLeftX = 0x75 - halfW;
    upTopY = 0x75 - halfH;
    for (colMin = 0; -height + upTopY + halfH + height >= 12; colMin--) {
      upLeftX -= width;
      upTopY -= height;
    }
    RowColumnMin[row] = colMin;

    leftX = 0x75 - halfW;
    topY = 0x75 - halfH;
    for (col = 0; height + topY + halfH <= 0xDE; col++) {
      leftX += width;
      topY += height;
    }
    RowColumnMax[row] = col;

    while (colMin <= -1 || col >= 0) {
      if (colMin <= -1) {
        if (GMaxSquare >= MAX_MAP_SQUARES) {
          stExit(7);
        }
        mapSquareTopY[GMaxSquare] = upTopY + halfH;
        mapSquareBottomY[GMaxSquare] = mapSquareTopY[GMaxSquare] + height;
        mapSquareLeftX[GMaxSquare] = upLeftX + halfW;
        mapSquareRightX[GMaxSquare] = mapSquareLeftX[GMaxSquare] + width;
        mapSquareColumn[GMaxSquare] = colMin;
        if (colMin < -1) {
          mapSquareSide[GMaxSquare] = 0;
        } else {
          mapSquareSide[GMaxSquare] = 1;
        }
        GMaxSquare++;
        upLeftX += width;
        upTopY += height;
        colMin++;
      }
      if (col >= 0) {
        if (GMaxSquare >= MAX_MAP_SQUARES) {
          stExit(7);
        }
        mapSquareTopY[GMaxSquare] = topY + halfH;
        mapSquareBottomY[GMaxSquare] = mapSquareTopY[GMaxSquare] + height;
        mapSquareLeftX[GMaxSquare] = leftX + halfW;
        mapSquareRightX[GMaxSquare] = mapSquareLeftX[GMaxSquare] + width;
        mapSquareColumn[GMaxSquare] = col;
        if (col > 0) {
          mapSquareSide[GMaxSquare] = 2;
        } else {
          mapSquareSide[GMaxSquare] = 1;
        }
        GMaxSquare++;
        leftX -= width;
        topY -= height;
        col--;
      }
    }
    rowMapSquareEnd[row] = GMaxSquare;
  }
  if (GMaxSquare != MAX_MAP_SQUARES) {
    printf("NEW MAXSQUARE %d \r", GMaxSquare);
    gameProcessKey();
  }

  GSMaxSquare = 0;
  for (row = 2; row >= 0; row--) {
    rowBandSquareFirst[row] = GSMaxSquare;
    width = scale[row] * 48 / 48;
    height = scale[row + 1] * 48 / 48;
    RowScreenX[row] = rowBandOrigin[row + 1] + scale[row + 1] * 60 / 48;
    RowScreenY[row] = rowBandOrigin[row] + scale[row] * 60 / 48;
    halfW = scale[row] * 39 / 48;
    halfH = scale[row + 1] * 39 / 48;

    leftX = 0x111 - halfW;
    topY = 0x111 - halfH;
    for (col = 0; -height + topY + halfH + height >= 0xEF; col--) {
      leftX -= width;
      topY -= height;
    }
    for (; col <= -1; col++) {
      if (GSMaxSquare >= MAX_BAND_SQUARES) {
        stExit(8);
      }
      SquareTopY[GSMaxSquare] = topY + halfH;
      SquareBottomY[GSMaxSquare] = SquareTopY[GSMaxSquare] + height;
      SquareLeftX[GSMaxSquare] = leftX + halfW;
      SquareRightX[GSMaxSquare] = SquareLeftX[GSMaxSquare] + width;
      squareColumn[GSMaxSquare] = col;
      if (col < -1) {
        squareSide[GSMaxSquare] = 0;
      } else {
        squareSide[GSMaxSquare] = 1;
      }
      GSMaxSquare++;
      leftX += width;
      topY += height;
    }

    leftX = 0x111 - halfW;
    topY = 0x111 - halfH;
    for (col = 0; height + topY + halfH <= 0x134; col++) {
      leftX += width;
      topY += height;
    }
    for (; col >= 0; col--) {
      if (GSMaxSquare >= MAX_BAND_SQUARES) {
        stExit(8);
      }
      SquareTopY[GSMaxSquare] = topY + halfH;
      SquareBottomY[GSMaxSquare] = SquareTopY[GSMaxSquare] + height;
      SquareLeftX[GSMaxSquare] = leftX + halfW;
      SquareRightX[GSMaxSquare] = SquareLeftX[GSMaxSquare] + width;
      squareColumn[GSMaxSquare] = col;
      if (col > 0) {
        squareSide[GSMaxSquare] = 2;
      } else {
        squareSide[GSMaxSquare] = 1;
      }
      GSMaxSquare++;
      leftX -= width;
      topY -= height;
    }
    rowBandSquareEnd[row] = GSMaxSquare;
  }
  if (GSMaxSquare != MAX_BAND_SQUARES) {
    printf("NEW SMAXSQUARE %d \r", GSMaxSquare);
    gameProcessKey();
  }
}


/* 3381:1f1d */

/* Whether the corners of map cell (x, y) are all above sea level.  The original tests the
   lower-left corner twice and never the lower-right one. */
unsigned char init_cellsFilled(int x, int y)
{
  if (GMapCells[y][x] == 0 || GMapCells[y][x + 1] == 0 ||
      GMapCells[y + 1][x] == 0 || GMapCells[y + 1][x] == 0) {
    return 0;
  }
  return 1;
}


/* 3381:1fa9 */

void clearEntities(void)
{
  EntityCount = 0;
}


/* 3381:1fba */

/* Free the leader sheets and the cached save-screen graphics. */
void freeLeaderData(void)
{
  int i;

  for (i = 0; i < GLeaderCount; i++) {
    stshFree(GLeaderSheets[i]);
  }
  GLeaderCount = 0;
  if (FAR_PTR(void, audioSaveCut1Ofs) != NULL) {
    stshFree(FAR_PTR(void, audioSaveCut1Ofs));
  }
  if (FAR_PTR(void, audioSaveCut2Ofs) != NULL) {
    stshFree(FAR_PTR(void, audioSaveCut2Ofs));
  }
  if (upperTextOfs != NULL) {
    stshFree(upperTextOfs);
  }
  upperTextOfs = NULL;
  FAR_PTR(void, audioSaveCut1Ofs) = NULL;
  FAR_PTR(void, audioSaveCut2Ofs) = NULL;
  clean_ring_buffer();
  if (FAR_PTR(void, CrossBlitPtr) != NULL) {
    stshFree(FAR_PTR(void, CrossBlitPtr));
  }
  FAR_PTR(void, CrossBlitPtr) = NULL;
  clearMiceProcessed();
}


/* 3381:20ee */

void freeGameResources(void)
{
  fmFreeAudio(1);
  freeLeaderData();
}


/* 3381:2101 */

/* Start a new game: reset the game state, generate a map and set the season palette. */
void init_resetGameState(void)
{
  void far *panel;
  unsigned char palette[768];

  GUnitCount = FIRST_FREE_UNIT;
  init_initGUnits();
  AgntFlag1 = 0;
  freeGameResources();
  GLeaderCount = 0;
  CurPartySlot = 0;
  PartySize = 5;
  PartyCount = 0;
  GRecordCount = 0;
  spyReportTimer = 0;
  seasonTimer = 0;
  unitUpdateTimer = 0;
  tickCountHi = 0;
  tickCountLo = 0;
  PlayerIndex = 0;
  seasonGroupBase = randBelow(3) * 3;
  if (GameRunning) {
    seasonGroupBase = 0;
    randomFeatureCount = 20;
  } else {
    randomFeatureCount = randBelow(20);
  }
  init_generateMap();
  clearSquareRecords();
  clearEntities();
  ovc24_markEngagedEntities();
  GfxRndSeed = 0x48;
  GfxRndSeed2 = 0x1E;
  SaveAuto = 1;
  TimerSeed.hi = 0;
  TimerSeed.lo = 0;
  GameTick = 0;
  _fmemset(promotionBandUsed, 0, sizeof(promotionBandUsed));
  promotionCount = 0;
  strongholdsDestroyed = 0;
  GHighScoreSaved = 0;
  GPromotableCount = 0;
  GPopulationHi = 0;
  GPopulationLo = 0;
  GGameInProgress = 0;
  GSeason = 0;
  GTimeLo = 0;
  if (Difficulty >= 3) {
    PlayerCount = 2;
  }
  GYear = 0;
  ListCount = 0;
  strongholdCheckPending = 0;
  panel = stshLoadGfx(FAR_PTR(cte_t, Lbm_nwpanel1));
  calcSeasonPalette(panel, palette);
  if (!GameRunning) {
    vgaSetPalette8bit(palette);
  }
  manage_mapPartySlots();
}


/* 3381:233e */

/* The height sample (x, y), or 0 outside the map. */
unsigned char init_getMapCell(int x, int y)
{
  if (x >= MAP_COLS || x < 0 || y >= MAP_ROWS || y < 0) {
    return 0;
  }
  return GMapCells[y][x];
}


/* 3381:237a */

void init_setMapCell(int x, int y, unsigned char height)
{
  if (x < MAP_COLS && x >= 0 && y < MAP_ROWS && y >= 0) {
    GMapCells[y][x] = height;
  }
}


/* 3381:23b5 */

/* The water bits of map cell (x, y), or 0 outside the map. */
unsigned char init_getMapFlags(int x, int y)
{
  if (x >= MAP_COLS || x < 0 || y >= MAP_ROWS || y < 0) {
    return 0;
  }
  return GMapFlags[y][x] & (MAPF_WATER1 | MAPF_WATER2);
}


/* 3381:23f9 */

/* The sum of the four corner heights of map cell (x, y). */
int init_sumMapCells2x2(int x, int y)
{
  return init_getMapCell(x, y) + init_getMapCell(x + 1, y) + init_getMapCell(x, y + 1) +
         init_getMapCell(x + 1, y + 1);
}


/* 3381:2452 */

/* Whether a river entering cell (x, y) in direction `dir` finds no water in the three cells
   beyond it (all neighbours except the one it came from). */
unsigned char init_riverCanEnter(int x, int y, unsigned char dir)
{
  unsigned char d;

  for (d = 0; d < 4; d++) {
    if (d != (dir ^ 2) && init_getMapFlags(x + DirStepX[d], y + DirStepY[d])) {
      return 0;
    }
  }
  return 1;
}


/* 3381:24c3 */

/* Choose the next step of a river at (x, y) flowing in direction `dir`: never straight back,
   not a third turn the same way in a row, preferably downhill into a cell with dry
   surroundings.  Updates the turn history; returns the direction. */
unsigned char init_pickDirection(int x, int y, unsigned char dir, unsigned char far *lastTurn,
                                 unsigned char far *sameTurns)
{
  unsigned char d;
  unsigned char start;
  unsigned char bestAnyDir;
  unsigned char bestOpenDir;
  unsigned char openDir;
  unsigned char triedDir;
  unsigned char turn;
  unsigned bestAny;
  unsigned bestOpen;
  unsigned sum;

  bestAny = init_sumMapCells2x2(x, y) + 20;
  bestOpen = bestAny;
  bestOpenDir = DIR_NONE;
  bestAnyDir = DIR_NONE;
  openDir = DIR_NONE;
  triedDir = DIR_NONE;
  start = randBelow(4);
  d = start;
  do {
    turn = (d - dir) & 3;
    if (turn != 2 && (*sameTurns < 2 || *lastTurn != turn)) {
      triedDir = d;
      sum = init_sumMapCells2x2(x + DirStepX[d], y + DirStepY[d]);
      if (sum <= bestAny) {
        bestAnyDir = d;
        bestAny = sum;
      }
      if (init_riverCanEnter(x + DirStepX[d], y + DirStepY[d], d)) {
        openDir = d;
        if (sum <= bestOpen) {
          bestOpenDir = d;
          bestOpen = sum;
        }
      }
    }
    d = (d + 1) & 3;
  } while (d != start);

  if (bestOpenDir != DIR_NONE) {
    d = bestOpenDir;
  } else if (openDir != DIR_NONE) {
    d = openDir;
  } else if (bestAnyDir != DIR_NONE) {
    d = bestAnyDir;
  } else {
    d = triedDir;
  }

  turn = (d - dir) & 3;
  if (turn != 0) {
    if (*lastTurn != turn) {
      *sameTurns = 0;
      *lastTurn = turn;
    } else {
      (*sameTurns)++;
    }
  }
  return d;
}


/* 3381:2651 */

/* init_rebuildMapFlags for the single map cell (x, y). */
void init_flagCellEdges(int x, int y)
{
  if (GMapFlags[y][x] & MAPF_FLIPPED) {
    if (!GMapCells[y + 1][x] && !GMapCells[y][x + 1] && !GMapCells[y][x]) {
      GMapFlags[y][x] |= MAPF_WATER1;
    }
    if (!GMapCells[y + 1][x] && !GMapCells[y][x + 1] && !GMapCells[y + 1][x + 1]) {
      GMapFlags[y][x] |= MAPF_WATER2;
    }
  } else {
    if (!GMapCells[y][x] && !GMapCells[y + 1][x + 1] && !GMapCells[y + 1][x]) {
      GMapFlags[y][x] |= MAPF_WATER1;
    }
    if (!GMapCells[y][x] && !GMapCells[y + 1][x + 1] && !GMapCells[y][x + 1]) {
      GMapFlags[y][x] |= MAPF_WATER2;
    }
  }
}


/* 3381:2883 */

/* Carve randomFeatureCount rivers: each starts at a random cell, which is lowered to its lowest
   corner, and flows (init_pickDirection) until it leaves the map, reaches open water or
   cannot go on.  Each step lowers the two corners it crosses to the river level and sets the
   cell's water bits for the bend it makes. */
void init_carveRivers(void)
{
  /* [from][to]: the water bits (and split) of a cell the river enters going `from` and leaves
     going `to` */
  unsigned char bendFlags[16] = { 0x03, 0x06, 0x00, 0x01, 0x05, 0x03, 0x01, 0x00,
                                  0x00, 0x02, 0x03, 0x05, 0x02, 0x00, 0x06, 0x03 };
  /* [dir][2]: the two corners on the side of a cell facing `dir` (bit 0 = +x, bit 1 = +y) */
  unsigned char sideCorners[8] = { 0, 1, 1, 3, 3, 2, 2, 0 };
  unsigned char level;
  unsigned char corner;
  unsigned char cornerB;
  unsigned char lastTurn;
  unsigned char sameTurns;
  int river;
  unsigned char prevDir;
  unsigned char dir;
  int x;
  int y;

  for (river = 0; river < randomFeatureCount; river++) {
    x = randBelow(MAP_COLS - 1);
    y = randBelow(MAP_ROWS - 1);
    level = 100;
    corner = init_getMapCell(x, y);
    if (corner < level) {
      level = corner;
    }
    corner = init_getMapCell(x + 1, y);
    if (corner < level) {
      level = corner;
    }
    corner = init_getMapCell(x, y + 1);
    if (corner < level) {
      level = corner;
    }
    corner = init_getMapCell(x + 1, y + 1);
    if (corner < level) {
      level = corner;
    }
    init_setMapCell(x, y, level);
    init_setMapCell(x + 1, y, level);
    init_setMapCell(x, y + 1, level);
    init_setMapCell(x + 1, y + 1, level);
    if (!level) {
      init_flagCellEdges(x, y);
      init_flagCellEdges(x - 1, y);
      init_flagCellEdges(x + 1, y);
      init_flagCellEdges(x, y - 1);
      init_flagCellEdges(x, y + 1);
    }

    lastTurn = 0;
    sameTurns = 0;
    prevDir = randBelow(4);
    for (;;) {
      if (x >= MAP_COLS - 1 || x < 0 || y >= MAP_ROWS - 1 || y < 0) {
        break;
      }
      if (!GMapCells[y][x] && !GMapCells[y][x + 1] && !GMapCells[y + 1][x] &&
          !GMapCells[y + 1][x + 1]) {
        break;
      }
      if ((GMapFlags[y][x] & (MAPF_WATER1 | MAPF_WATER2)) == (MAPF_WATER1 | MAPF_WATER2)) {
        break;
      }
      if (GMapFlags[y][x] & (MAPF_WATER1 | MAPF_WATER2)) {
        GMapFlags[y][x] |= MAPF_WATER1 | MAPF_WATER2;
      }
      dir = init_pickDirection(x, y, prevDir, &lastTurn, &sameTurns);
      if (dir == DIR_NONE) {
        break;
      }
      if (prevDir == (dir ^ 2)) {
        break;
      }
      if (!bendFlags[prevDir * 4 + dir]) {
        break;
      }
      GMapFlags[y][x] &= ~MAPF_FLIPPED;
      GMapFlags[y][x] |= bendFlags[prevDir * 4 + dir];

      corner = init_getMapCell(x + (sideCorners[prevDir * 2] & 1),
                               y + (sideCorners[prevDir * 2] >> 1));
      cornerB = init_getMapCell(x + (sideCorners[prevDir * 2 + 1] & 1),
                                y + (sideCorners[prevDir * 2 + 1] >> 1));
      if (corner < level) {
        level = corner;
      }
      if (cornerB < level) {
        level = cornerB;
      }
      init_setMapCell(x + (sideCorners[dir * 2] & 1), y + (sideCorners[dir * 2] >> 1), level);
      init_setMapCell(x + (sideCorners[dir * 2 + 1] & 1), y + (sideCorners[dir * 2 + 1] >> 1),
                      level);
      if (!level) {
        init_flagCellEdges(x, y);
        init_flagCellEdges(x - 1, y);
        init_flagCellEdges(x + 1, y);
        init_flagCellEdges(x, y - 1);
        init_flagCellEdges(x, y + 1);
      }
      x += DirStepX[dir];
      y += DirStepY[dir];
      prevDir = dir;
    }
  }
}


/* 3381:2d36 */

/* Recompute the exit bits of every map cell. */
void init_rebuildAllDirectionFlags(void)
{
  int x;
  int y;
  unsigned char dir;

  for (x = 0; x < MAP_COLS; x++) {
    for (y = 0; y < MAP_ROWS; y++) {
      for (dir = 0; dir < 4; dir++) {
        if ((unsigned char)bldrec_linksInDir(x, y, dir)) {
          GMapFlags[y][x] |= MAPF_EXIT(dir);
        }
      }
    }
  }
}


/* 3381:2d9e */

/* Build GrayscalePalette: for every colour of the panel palette, the grey ramp entry for its
   brightest component. */
void init_grayscale_palette(void)
{
  unsigned char ramp[11] = { 0x01, 0xDF, 0xDE, 0xDD, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08 };
  unsigned char far *rgb;
  void far *panel;
  int i;
  unsigned bright;

  if (FAR_PTR(unsigned char, GrayscalePalette) == NULL) {
    FAR_PTR(unsigned char, GrayscalePalette) = stshAlloc(0x100);
  }
  panel = stshLoadGfx(FAR_PTR(cte_t, Lbm_nwpanel1));
  rgb = panel;
  FAR_PTR(unsigned char, GrayscalePalette)[0] = 0;
  for (i = 1; i < 0x100; i++) {
    bright = rgb[i * 3];
    if (rgb[i * 3 + 1] > bright) {
      bright = rgb[i * 3 + 1];
    }
    if (rgb[i * 3 + 2] > bright) {
      bright = rgb[i * 3 + 2];
    }
    FAR_PTR(unsigned char, GrayscalePalette)[i] = ramp[bright * 11 >> 6];
  }
}


/* 3381:2e9a */

/* Lower-case `s` in place and remove its spaces. */
void init_normalizeName(char far *s)
{
  int src;
  int dst;

  if (s != NULL) {
    src = 0;
    dst = 0;
    while (s[src] != '\0') {
      if (s[src] != ' ') {
        s[dst] = tolower(s[src]);
        dst++;
      }
      src++;
    }
    s[dst] = '\0';
  }
}


/* 3381:2ee2 */

/* Ask for a word from the manual (page CpPages[n], line CpLines[n]).  Four empty answers end
   the game.  The original computes the comparison with the expected word but masks the result
   away, so any non-empty answer is accepted. */
void copyProtectionCheck(void)
{
  unsigned char code;
  unsigned char attempts;
  char far *buf;
  char far *answer;
  char text[80];

  if (CopyProtectionDone != 0) {
    return;
  }
  code = randBelow(25);
  for (attempts = 0; ; attempts++) {
    if (attempts >= 4) {
      if (SaveAuto) {
        stSave(0);
      }
      stExit(0);
    }
    saveui_blitPanel();
    TextBlitX = 0x16;
    TextBlitY = 0x0C;
    blitText("Stronghold copy protection.", FAR_PTR(byte, Font03), 0xDE, 8);
    TextBlitX = 0x16;
    TextBlitY = 0x2F;
    blitText(stsprintf(text, "Turn to page #%d of the manual.", CpPages[code]),
             FAR_PTR(byte, Font03), 0xDE, 8);
    TextBlitX = 0x16;
    TextBlitY = 0x43;
    blitText(stsprintf(text, "Including titles, count to line #%d.", CpLines[code]),
             FAR_PTR(byte, Font03), 0xDE, 8);
    TextBlitX = 0x16;
    TextBlitY = 0x57;
    blitText("Enter the first word.", FAR_PTR(byte, Font03), 0xDE, 8);
    answer = NULL;
    buf = stshAlloc(2);
    buf[0] = CPKeys[code][0];
    buf[1] = '\0';
    answer = uiReadString(NULL, 6, buf);
    init_normalizeName(answer);
    if (UserWantsExit) {
      if (SaveAuto) {
        stSave(0);
      }
      stExit(0);
    }
    if (answer != NULL && (_fstricmp(answer, CPKeys[code]) & 0) == 0) {
      stshFree(answer);
      break;
    }
  }
  saveui_blitPanel();
  CopyProtectionDone = 1;
}
