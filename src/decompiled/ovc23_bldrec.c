/*
 * ovc23_bldrec.c - construction records (GRecords) and the map cells they change.
 * original: 55fe:0000 - 55fe:345d (26 functions)
 *
 * A construction record (grec_t, 0x12 bytes, at most 50 in GRecords) describes a building of
 * the player's faction that is still being built, or a demolition (bldType 0).  The module
 * creates and removes records, places finished buildings into the unit grid and keeps the
 * direction-link and water bits of the map flag words (GMapFlags) up to date, and draws the
 * building sites under the four cursor columns of the 3-D view.
 *
 * The cursor (view centre) is (GfxRndSeed, GfxRndSeed2); its four columns are
 * GfxRndSeed - 2 .. GfxRndSeed + 1, indexed 0..3 in GTileRecords / CursorColTail.
 */
#include "recovered.h"

#define MAX_RECORDS     50
#define NO_RECORD       0xFFFFu

#define MAP_W           148             /* map columns */
#define MAP_H           60              /* map rows */
#define MAPF_WATER      0x0003          /* map flag bits: cell is flooded */
#define MAPF_SIDES      0x3000          /* map flag bits: 0x1000 << faction, units present */

/* The sprite tables are arrays of far pointers kept as consecutive Ofs/Seg word pairs in
   DGROUP; the loader (ovc48) fills them.  An entry named here is the table's element 0. */
/* BldFlags viewed as [bldType][side]: the animation sequence of a building seen from a side. */
#define BldAnims          ((uint8_t (far *)[3])BldFlags)
#define GFX_TABLE(first)  ((stgo_t far * far *)&first)
#define GFX_ENTRY(name)   (*(stgo_t far * far *)&name)
#define CsiteLargeAnim    GFX_TABLE(csite5Ofs)          /* 0x8a29: 32 frames */
#define CsiteLargeFrames  GFX_TABLE(csite2Ofs)          /* 0x8aa9: 24 frames */
#define CsiteSmallFrames  GFX_TABLE(csite1Ofs)          /* 0x8b09: 23 frames */
#define WorkerFrames1     GFX_TABLE(tmstrsSprites1Ofs)  /* 0x90ee: 5 frames */
#define WorkerFrames2     GFX_TABLE(tmstrsSprites2Ofs)  /* 0x9102: 8 frames */
#define WorkerFrames3     GFX_TABLE(tmstrsSprites3Ofs)  /* 0x9122: 7 frames */
#define WorkerFrames4     GFX_TABLE(tmstrsSprites4Ofs)  /* 0x913e: 7 frames */
#define WorkerFrames5     GFX_TABLE(tmstrsSprites5Ofs)  /* 0x915a: 17 frames */
#define WorkerFrames6     GFX_TABLE(tmstrsSprites8Ofs)  /* 0x919e: 14 frames */

/* Delete record `i` from GRecords, closing the gap. */
#define DELETE_RECORD(i) \
  do { \
    if ((i) + 1 < GRecordCount) { \
      _fmemmove(&GRecords[i], &GRecords[(i) + 1], (GRecordCount - (i) - 1) * sizeof(grec_t)); \
    } \
    GRecordCount--; \
  } while (0)

/* 2410:90ea: per cursor column, 1 when GTileRecords[col] is a record that started in a column
   further left.  Not in the original's symbol table and missing from st_globals*.c. */
uint8_t CursorColTail[4];


/* 55fe:0000 */

/* Rebuild the per-column record table of the cursor (GTileRecords, CursorColTail) and pick the
   cursor's ambient sound (CurSfxType3) from what lies under the four cursor columns. */
void bldrec_updateCursorColumns(void)
{
  unsigned sides;
  int i;
  int alignedX;
  unsigned rec;
  unsigned char width;
  int ofs;
  unsigned char sfx;
  int sizeSum;
  unsigned char minLevel;
  unsigned char bigCount;
  unsigned unitIdx;
  unsigned char bldType;
  unsigned char owner;

  sides = 0;
  alignedX = alignUp4(GfxRndSeed);
  for (i = 0; i < 4; i++) {
    sides |= GMapFlags[GfxRndSeed2][alignedX + i - 2] & MAPF_SIDES;
  }
  cursorRecordFound = 0;
  _fmemset(GTileRecords, 0xFF, sizeof(GTileRecords));
  _fmemset(CursorColTail, 0, sizeof(CursorColTail));
  for (rec = 0; rec < GRecordCount; rec++) {
    if (GRecords[rec].y != GfxRndSeed2) {
      continue;
    }
    if ((GRecords[rec].kind & 1) == 0) {
      continue;
    }
    width = GRecords[rec].width;
    ofs = GRecords[rec].x - ((int)GfxRndSeed - 2);
    if (ofs + width - 1 < 0 || ofs > 3) {
      continue;
    }
    if (GRecords[rec].buildTimer > 20000) {
      GRecords[rec].buildTimer = 3;
    }
    for (i = 0; i < width; i++) {
      if (i + ofs >= 0 && i + ofs <= 3) {
        GTileRecords[i + ofs] = rec;
        if (i > 0) {
          CursorColTail[ofs + i] = 1;
        }
      }
    }
    cursorRecordFound = 1;
  }

  CurSfxType3 = 0xFF;
  if (!(!GOngoingBattle)) {
    return;
  }
  if (sides == MAPF_SIDES) {
    return;
  }
  if (cursorRecordFound) {
    CurSfxType3 = 0x70;
    return;
  }
  sfx = 0;
  sizeSum = 0;
  minLevel = 0xFF;
  bigCount = 0;
  for (i = -2; i <= 1; i++) {
    unitIdx = ovc45_getUnitIndex(GfxRndSeed + i, GfxRndSeed2);
    bldType = ovc45_getUnitType(GfxRndSeed + i, GfxRndSeed2);
    owner = GUnits[unitIdx].unitType;
    if (unitIdx >= 0xF8 && owner != 0xFF && !GLeaderSheets[owner]->faction &&
        GUnits[unitIdx].level <= minLevel) {
      minLevel = GUnits[unitIdx].level;
    }
    if (!GLeaderSheets[owner]->faction && GUnits[unitIdx].unitType != 0xFF) {
      sizeSum += BuildingTypes[bldType].size;
    }
    sfx = BuildingTypes[bldType].sfxType;
    if (GUnits[unitIdx].level >= 6 && sfx == 0x86) {
      bigCount++;
      if (bigCount < 2) {
        sfx = 0;
      }
    }
    if (sfx) {
      if (CurSfxType3 == 0xFF) {
        CurSfxType3 = sfx;
      } else if (!randBelow(2)) {
        CurSfxType3 = sfx;
      }
    }
  }
  if (sides == 0x1000 && CurSfxType3 == 0xFF && minLevel != 0xFF) {
    if (minLevel < 5) {
      CurSfxType3 = 0x61;
    } else if (sizeSum >= 3) {
      CurSfxType3 = 0x5E;
    }
  }
  if (CurSfxType3 != 0xFF) {
    return;
  }
  switch ((unsigned char)constr_placementQuality(GfxRndSeed, GfxRndSeed2 + 1)) {
  case 0:
    CurSfxType3 = 0x80;
    break;
  case 1:
    CurSfxType3 = 0x83;
    break;
  case 2:
    if (GSeason == 2) {
      CurSfxType3 = 0x7A;
    } else {
      CurSfxType3 = 0x76;
    }
    break;
  case 3:
    if (GSeason == 2) {
      CurSfxType3 = 0x7A;
    } else {
      CurSfxType3 = 0x7D;
    }
    break;
  case 4:
    CurSfxType3 = 0x7A;
    break;
  }
}


/* 55fe:0487 */

/* Stamp GameTick on the records of `faction` overlapping the 4-column window around x on row
   y and count their countdowns down; a record whose countdown reaches 0 is marked done.
   Returns whether any record matched. */
unsigned char bldrec_tickRecordsAt(int x, int y, unsigned char faction)
{
  unsigned char found;
  unsigned char party;
  unsigned i;

  x = alignUp4(x);
  found = 0;
  for (i = 0; i < GRecordCount; i++) {
    if (GRecords[i].y != y) {
      continue;
    }
    if ((unsigned)(x + 1) < GRecords[i].x) {
      continue;
    }
    if (GRecords[i].x + GRecords[i].width - 1 < (unsigned)(x - 2)) {
      continue;
    }
    party = GRecords[i].party;
    if (party == 0xFF) {
      continue;
    }
    if (GLeaderSheets[party]->faction == faction) {
      GRecords[i].tick = GameTick;
      if (GRecords[i].countdown) {
        GRecords[i].countdown--;
      }
      if (!GRecords[i].countdown) {
        GRecords[i].state = 1;
      }
      found = 1;
    }
  }
  return found;
}


/* 55fe:05db */

/* Whether (x,y) lies in the cursor's 4-column window. */
unsigned char bldrec_isCursorCell(int x, int y)
{
  if (alignUp4(x) == alignUp4(GfxRndSeed) && GfxRndSeed2 == y) {
    return 1;
  }
  return 0;
}


/* 55fe:0617 */

/* Ground height under a building of type `bldType` at cursor column `col`: the mean of its
   four corner samples, but no lower than the lower back corner minus cornerShadeBias. */
int bldrec_buildingGroundLevel(int col, int bldType)
{
  int level;
  int cellTL;
  int cellTR;
  int cellBL;
  int cellBR;
  int cornerTL;
  int cornerBL;
  int cornerTR;
  int cornerBR;
  int bias;

  cornerTL = constr_sampleCorner(col, -1, &cellTL);
  cornerBL = constr_sampleCorner(col, 0, &cellBL);
  if (BuildingTypes[bldType].size <= 1) {
    cornerTR = constr_sampleCorner(col + 1, -1, &cellTR);
    cornerBR = constr_sampleCorner(col + 1, 0, &cellBR);
  } else if (BuildingTypes[bldType].size <= 2) {
    cornerTR = constr_sampleCorner(col + 2, -1, &cellTR);
    cornerBR = constr_sampleCorner(col + 2, 0, &cellBR);
  } else {
    cornerTR = constr_sampleCorner(col + 4, -1, &cellTR);
    cornerBR = constr_sampleCorner(col + 4, 0, &cellBR);
  }
  bias = cornerShadeBias[0];
  level = (cornerBL + cornerTL + cornerTR + cornerBR) >> 2;
  if ((cornerTL - bias < cornerTR - bias ? cornerTL - bias : cornerTR - bias) > level) {
    level = cornerTL - bias < cornerTR - bias ? cornerTL - bias : cornerTR - bias;
  }
  return level;
}


/* 55fe:0768 */

/* Ground height under a construction site `width` columns wide at cursor column `col`
   (a 4-wide site samples columns col+1 and col+2). */
int bldrec_siteGroundLevel(int col, int width)
{
  int cornerTL;
  int cornerBL;
  int cornerTR;
  int cornerBR;
  int cellTL;
  int cellTR;
  int cellBL;
  int cellBR;
  int level;

  if (width == 4) {
    cornerTL = constr_sampleCorner(col + 1, -1, &cellTL);
    cornerBL = constr_sampleCorner(col + 1, 0, &cellBL);
    cornerTR = constr_sampleCorner(col + 2, -1, &cellTR);
    cornerBR = constr_sampleCorner(col + 2, 0, &cellBR);
  } else {
    cornerTL = constr_sampleCorner(col, -1, &cellTL);
    cornerBL = constr_sampleCorner(col, 0, &cellBL);
    cornerTR = constr_sampleCorner(col + width, -1, &cellTR);
    cornerBR = constr_sampleCorner(col + width, 0, &cellBR);
  }
  level = (cornerBL + cornerTL + cornerTR + cornerBR) >> 2;
  if ((cornerTL < cornerTR ? cornerTL : cornerTR) > level) {
    level = cornerTL < cornerTR ? cornerTL : cornerTR;
  }
  return level;
}


/* 55fe:0863 */

/* Draw the animated buildings and the construction sites of the cursor row (map row 0 of
   the view) into `clip`, then redraw the row's squares if anything was drawn. */
void bldrec_drawCursorRow(brect_t far *clip)
{
  int level;
  int rec;
  int bldType;
  unsigned char drew;
  int col;
  unsigned sq;

  drew = 0;
  GAnimPlaying = 0;
  for (sq = rowMapSquareFirst[0]; sq < rowMapSquareEnd[0]; sq++) {
    col = mapSquareColumn[sq];
    if (col < -2 || col > 1) {
      continue;
    }
    bldType = constr_setHighlightAtOffset(col, 0);
    if (BldAnims[bldType][mapSquareSide[sq]]) {
      level = bldrec_buildingGroundLevel(col, bldType);
      animAdvance(col, BldAnims[bldType][mapSquareSide[sq]], mapSquareLeftX[sq],
                  bandOrigin[0] - level, clip);
      drew = 1;
    }
    if (GTileRecords[col + 2] == NO_RECORD) {
      continue;
    }
    if (!CursorColTail[col + 2]) {
      rec = GTileRecords[col + 2];
      level = bldrec_siteGroundLevel(col, GRecords[rec].width);
      bldrec_drawSite(mapSquareLeftX[sq], bandOrigin[0] - level, rec, clip);
      drew = 1;
    } else if (col + 2 == 0) {
      /* the record starts left of the window: draw it from its true left edge */
      rec = GTileRecords[col + 2];
      level = bldrec_siteGroundLevel(col, GRecords[rec].width);
      bldrec_drawSite((int)mapSquareLeftX[sq] - 0x30, bandOrigin[0] - level, rec, clip);
      drew = 1;
    }
  }
  if (drew) {
    constr_drawSquare(clip);
  }
}


/* 55fe:0a56 */

/* Whether the cell left of (x,y) holds a building at least 2 columns wide. */
unsigned char bldrec_leftIsWide(int x, int y)
{
  unsigned char bldType;

  bldType = GUnits[GUnitGrid[x - 1][y]].bldType;
  if (BuildingTypes[bldType].size >= 2) {
    return 1;
  }
  return 0;
}


/* 55fe:0aba */

/* Request an agent redraw when (x,y) lies under one of the four cursor columns. */
void bldrec_markCursorDirty(int x, int y)
{
  if (GfxRndSeed2 == y && (int)GfxRndSeed - 2 <= x && (int)GfxRndSeed + 1 >= x) {
    AgntClearFlag = 1;
  }
}


/* 55fe:0af5 */

/* Whether the cell (x,y) links in direction `dir` (0 up, 1 right, 2 down, 3 left): true when
   the neighbour is not walkable, or the building there has the direction's link bit (1 for
   vertical, 2 for horizontal).  Directions 2 and 3 test the cell itself. */
unsigned char bldrec_linksInDir(int x, int y, unsigned char dir)
{
  unsigned char bldType;

  if (!attact_canPlaceUnit(x + DirStepX[dir], y + DirStepY[dir])) {
    return 1;
  }
  switch (dir) {
  case 0:
    bldType = GUnits[GUnitGrid[x][y - 1]].bldType;
    if (bldType < 0xF8 && (BuildingTypes[bldType].flags & 1)) {
      return 1;
    }
    break;
  case 1:
    bldType = GUnits[GUnitGrid[x + 1][y]].bldType;
    if (bldType < 0xF8 && (BuildingTypes[bldType].flags & 2)) {
      return 1;
    }
    break;
  case 2:
    bldType = GUnits[GUnitGrid[x][y]].bldType;
    if (bldType < 0xF8 && (BuildingTypes[bldType].flags & 1)) {
      return 1;
    }
    break;
  case 3:
    bldType = GUnits[GUnitGrid[x][y]].bldType;
    if (bldType < 0xF8 && (BuildingTypes[bldType].flags & 2)) {
      return 1;
    }
    break;
  }
  return 0;
}


/* 55fe:0cdf */

/* Like bldrec_linksInDir, but the neighbour must be walkable and its building must also have
   flag 0x20. */
unsigned char bldrec_linksFlag20InDir(int x, int y, unsigned char dir)
{
  unsigned char bldType;

  if (!attact_canPlaceUnit(x + DirStepX[dir], y + DirStepY[dir])) {
    return 0;
  }
  switch (dir) {
  case 0:
    bldType = GUnits[GUnitGrid[x][y - 1]].bldType;
    if (bldType < 0xF8 && (BuildingTypes[bldType].flags & 1) &&
        (BuildingTypes[bldType].flags & 0x20)) {
      return 1;
    }
    break;
  case 1:
    bldType = GUnits[GUnitGrid[x + 1][y]].bldType;
    if (bldType < 0xF8 && (BuildingTypes[bldType].flags & 2) &&
        (BuildingTypes[bldType].flags & 0x20)) {
      return 1;
    }
    break;
  case 2:
    bldType = GUnits[GUnitGrid[x][y]].bldType;
    if (bldType < 0xF8 && (BuildingTypes[bldType].flags & 1) &&
        (BuildingTypes[bldType].flags & 0x20)) {
      return 1;
    }
    break;
  case 3:
    bldType = GUnits[GUnitGrid[x][y]].bldType;
    if (bldType < 0xF8 && (BuildingTypes[bldType].flags & 2) &&
        (BuildingTypes[bldType].flags & 0x20)) {
      return 1;
    }
    break;
  }
  return 0;
}


/* 55fe:0f39 */

/* Recompute the link bits of map cell (x,y): 0x10 << dir from bldrec_linksInDir and
   0x100 << dir from bldrec_linksFlag20InDir. */
void bldrec_updateLinkFlags(int x, int y)
{
  unsigned char dir;

  if (x >= MAP_W || x < 0 || y >= MAP_H || y < 0) {
    return;
  }
  GMapFlags[y][x] &= 0xFF0F;
  for (dir = 0; dir < 4; dir++) {
    if (bldrec_linksInDir(x, y, dir)) {
      GMapFlags[y][x] |= 0x10 << dir;
    }
    if (bldrec_linksFlag20InDir(x, y, dir)) {
      GMapFlags[y][x] |= 0x100 << dir;
    }
  }
}


/* 55fe:1005 */

/* Put a building of type `bldType` owned by `party` on cell (x,y) and update everything that
   depends on the cell: link flags, bridges over water (kind 2), flooding when a bridge is
   removed, the spawn list and the visibility map. */
void bldrec_placeBuilding(int x, int y, unsigned char bldType, unsigned char party)
{
  unsigned newIdx;
  int oldIdx;
  unsigned char oldType;

  oldIdx = GUnitGrid[x][y];
  oldType = GUnits[oldIdx].bldType;
  if (BuildingTypes[oldType].flags2 & 4) {
    strongholdCheckPending = 1;
  }
  newIdx = setCellUnit(x, y, bldType, party);
  if ((BuildingTypes[bldType].flags & 2) == 2) {
    bldrec_markCursorDirty(x, y);
  }
  if ((BuildingTypes[bldType].flags & 0xF) || (BuildingTypes[oldType].flags & 0xF)) {
    bldrec_updateLinkFlags(x, y);
  }
  if ((BuildingTypes[oldType].flags & 1) || (BuildingTypes[bldType].flags & 1)) {
    bldrec_updateLinkFlags(x, y + 1);
  }
  if ((BuildingTypes[bldType].flags & 2) || (BuildingTypes[oldType].flags & 2)) {
    bldrec_updateLinkFlags(x - 1, y);
  }
  if ((BuildingTypes[bldType].flags & 3) == 3 || (BuildingTypes[oldType].flags & 3) == 3) {
    bldrec_updateLinkFlags(x + 1, y);
    bldrec_updateLinkFlags(x, y + 1);
  }

  if (BuildingTypes[bldType].kind == 2) {
    /* a bridge drains the water it spans */
    if (GMapFlags[y + 1][x] & MAPF_WATER) {
      GUnits[newIdx].flags |= 4;
      GMapFlags[y + 1][x] &= ~MAPF_WATER;
    }
    if (BuildingTypes[bldType].flags & 4) {
      if (GMapFlags[y + 1][x - 1] & MAPF_WATER) {
        GUnits[newIdx].flags |= 8;
        GMapFlags[y + 1][x - 1] &= ~MAPF_WATER;
        bldrec_updateLinkFlags(x - 2, y);
        bldrec_updateLinkFlags(x - 1, y - 1);
        bldrec_updateLinkFlags(x - 1, y + 1);
      }
      if (GMapFlags[y + 1][x + 1] & MAPF_WATER) {
        GUnits[newIdx].flags |= 0x10;
        GMapFlags[y + 1][x + 1] &= ~MAPF_WATER;
        bldrec_updateLinkFlags(x + 1, y - 1);
        bldrec_updateLinkFlags(x + 1, y + 1);
        bldrec_updateLinkFlags(x + 2, y);
      }
    }
    if (BuildingTypes[bldType].flags & 8) {
      if (GMapFlags[y][x] & MAPF_WATER) {
        GUnits[newIdx].flags |= 8;
        GMapFlags[y][x] &= ~MAPF_WATER;
        bldrec_updateLinkFlags(x - 1, y - 1);
        bldrec_updateLinkFlags(x + 1, y - 1);
        bldrec_updateLinkFlags(x, y - 2);
      }
      if (GMapFlags[y + 2][x] & MAPF_WATER) {
        GUnits[newIdx].flags |= 0x10;
        GMapFlags[y + 2][x] &= ~MAPF_WATER;
        bldrec_updateLinkFlags(x - 1, y + 1);
        bldrec_updateLinkFlags(x + 1, y + 1);
        bldrec_updateLinkFlags(x, y + 2);
      }
    }
    bldrec_updateLinkFlags(x, y);
    bldrec_updateLinkFlags(x + 1, y);
    bldrec_updateLinkFlags(x - 1, y);
    bldrec_updateLinkFlags(x, y - 1);
    bldrec_updateLinkFlags(x, y + 1);
  }

  if (BuildingTypes[oldType].kind == 2) {
    /* a bridge was removed: the water it drained comes back */
    bldrec_markCursorDirty(x, y);
    if (GUnits[oldIdx].flags & 4) {
      bldrec_floodCell(x, y);
    }
    if (BuildingTypes[oldType].flags == 4) {
      if (ovc45_getUnitType(x - 1, y) == 0 && (GUnits[oldIdx].flags & 8)) {
        bldrec_markCursorDirty(x - 1, y);
        bldrec_floodCell(x - 1, y);
        bldrec_updateLinkFlags(x - 1, y - 1);
        bldrec_updateLinkFlags(x - 1, y + 1);
        bldrec_updateLinkFlags(x - 2, y);
      }
      if (ovc45_getUnitType(x + 1, y) == 0 && (GUnits[oldIdx].flags & 0x10)) {
        bldrec_markCursorDirty(x + 1, y);
        bldrec_floodCell(x + 1, y);
        bldrec_updateLinkFlags(x + 1, y - 1);
        bldrec_updateLinkFlags(x + 1, y + 1);
        bldrec_updateLinkFlags(x + 2, y);
      }
    } else if (BuildingTypes[oldType].flags == 8) {
      if (ovc45_getUnitType(x, y - 1) == 0 && (GUnits[oldIdx].flags & 8)) {
        bldrec_markCursorDirty(x, y - 1);
        bldrec_floodCell(x, y - 1);
        bldrec_updateLinkFlags(x - 1, y - 1);
        bldrec_updateLinkFlags(x + 1, y - 1);
        bldrec_updateLinkFlags(x, y - 2);
      }
      if (ovc45_getUnitType(x, y + 1) == 0 && (GUnits[oldIdx].flags & 0x10)) {
        bldrec_markCursorDirty(x, y + 1);
        bldrec_floodCell(x, y + 1);
        bldrec_updateLinkFlags(x - 1, y + 1);
        bldrec_updateLinkFlags(x + 1, y + 1);
        bldrec_updateLinkFlags(x, y + 2);
      }
    }
    bldrec_updateLinkFlags(x, y);
    bldrec_updateLinkFlags(x + 1, y);
    bldrec_updateLinkFlags(x - 1, y);
    bldrec_updateLinkFlags(x, y - 1);
    bldrec_updateLinkFlags(x, y + 1);
  }

  if (BuildingTypes[bldType].unitType == 0x12 && ListCount < 5) {
    LeaderSpawnUnits[ListCount] = newIdx;
    ListCount++;
  }
  if (BuildingTypes[bldType].sight != 0 || BuildingTypes[oldType].sight != 0) {
    unit_markVisibility();
  }
}


/* 55fe:1803 */

void bldrec_removeRecord(int index)
{
  DELETE_RECORD(index);
  bldrec_updateCursorColumns();
}


/* 55fe:184e */

/* Start building `bldType` (0: demolish) for `party` at (x,y).  Records under the new
   building are removed and its extra columns are cleared.  A non-player faction builds
   instantly; for the player a record is appended (evicting the oldest off-screen one when the
   table is full).  `mode` is 1 for an order from the user interface.  *onScreen is set when a
   changed cell is visible. */
void createConstructionRecord(unsigned char bldType, int x, int y, unsigned char far *onScreen,
                              unsigned char party, char mode)
{
  unsigned char buildTime;
  unsigned char siteWidth;
  unsigned char siteType;
  int i;
  int rec;
  unsigned bestAge;
  unsigned best;

  for (i = 0; i < BuildingTypes[bldType].size; i++) {
    rec = bldrec_findRecordAt(x + i, y);
    if (rec >= 0) {
      bldrec_removeRecord(rec);
    }
  }
  if (bldrec_leftIsWide(x, y)) {
    bldrec_placeBuilding(x - 1, y, 0, party);
    if (ovc22_isOnScreenRow(x - 1, y)) {
      *onScreen = 1;
    }
  }
  for (i = 1; i < BuildingTypes[bldType].size; i++) {
    bldrec_placeBuilding(x + i, y, 0, party);
    if (ovc22_isOnScreenRow(x + i, y)) {
      *onScreen = 1;
    }
  }

  if (GLeaderSheets[party]->faction != 0) {
    bldrec_placeBuilding(x, y, bldType, party);
    if (ovc22_isOnScreenRow(x, y)) {
      *onScreen = 1;
    }
  } else {
    if (GRecordCount >= MAX_RECORDS) {
      bestAge = 0;
      best = NO_RECORD;
      for (i = 0; i < GRecordCount; i++) {
        if (!ovc22_isOnScreenRow(GRecords[i].x, GRecords[i].y) &&
            GameTick - GRecords[i].tick >= bestAge) {
          bestAge = GameTick - GRecords[i].tick;
          best = i;
        }
      }
      if (best == NO_RECORD) {
        for (i = 0; i < GRecordCount; i++) {
          if (GameTick - GRecords[i].tick >= bestAge) {
            bestAge = GameTick - GRecords[i].tick;
            best = i;
          }
        }
      }
      if (best == NO_RECORD) {
        return;
      }
      i = best;
      DELETE_RECORD(i);
    }
    _fmemset(&GRecords[GRecordCount], 0, sizeof(grec_t));
    GRecords[GRecordCount].bldType = bldType;
    GRecords[GRecordCount].x = x;
    GRecords[GRecordCount].y = y;
    GRecords[GRecordCount].party = party;
    if (bldrec_leftIsWide(x, y)) {
      siteType = GUnits[GUnitGrid[x - 1][y]].bldType;
    } else {
      siteType = GUnits[GUnitGrid[x][y]].bldType;
    }
    buildTime = BuildingTypes[siteType].buildTime;
    siteWidth = BuildingTypes[siteType].size;
    if (buildTime < 1) {
      buildTime = 1;
    }
    if (BuildingTypes[bldType].minBuildTime <= buildTime) {
      GRecords[GRecordCount].frameCount = buildTime;
    } else {
      GRecords[GRecordCount].frameCount = BuildingTypes[bldType].minBuildTime;
    }
    GRecords[GRecordCount].tick = GameTick;
    GRecords[GRecordCount].buildTimer = 0;
    GRecords[GRecordCount].countdownStart =
        bldrec_applyBuildBonus(BuildingTypes[bldType].expinc, party, GRecordCount);
    if (!GRecords[GRecordCount].countdownStart) {
      GRecords[GRecordCount].countdownStart = 1;
    }
    if (!bldType) {
      if (bldrec_leftIsWide(x, y)) {
        GRecords[GRecordCount].x--;
      }
      GRecords[GRecordCount].width = siteWidth;
      if (mode != 1) {
        GRecords[GRecordCount].countdownStart = mode;
        GRecords[GRecordCount].state = 0;
      } else {
        GRecords[GRecordCount].state = 1;
      }
      GRecords[GRecordCount].kind |= 3;
    } else {
      GRecords[GRecordCount].width = BuildingTypes[bldType].size;
      if (mode) {
        bldrec_placeBuilding(x, y, 0, party);
        if (ovc22_isOnScreenRow(x, y)) {
          *onScreen = 1;
        }
      }
      GRecords[GRecordCount].state = 0;
    }
    GRecords[GRecordCount].frame = 0;
    GRecords[GRecordCount].countdown = GRecords[GRecordCount].countdownStart;
    GRecordCount++;
    bldrec_checkAbandoned(GRecordCount - 1);
    bldrec_updateCursorColumns();
  }
}


/* 55fe:1e87 */

/* createConstructionRecord for orders from the user interface (mode 1). */
void createConstructionRecordFar(unsigned char bldType, int x, int y, unsigned char far *onScreen,
                                 unsigned char party)
{
  createConstructionRecord(bldType, x, y, onScreen, party, 1);
}


/* 55fe:1ea9 */

/* Draw the scaffolding of one 2-column piece of a construction site, frames stacked upward
   from (x,y); the topmost frame shows the workers (tmstrs) while it is being built. */
void bldrec_drawLargeSite(int x, int y, int rec, brect_t far *clip)
{
  unsigned seed;
  int ofs;
  stgo_t far *gfx;
  int sy;
  int i;
  int frames;
  unsigned char state;
  unsigned char frame;
  unsigned timer;

  frames = GRecords[rec].frameCount;
  timer = GRecords[rec].buildTimer;
  state = GRecords[rec].state;
  frame = GRecords[rec].frame;
  if (frame < frames) {
    frames = frame + 1;
  }
  sy = y - frames * 0x26 - 0x32;
  x = x - 1;
  for (i = frames - 1; i >= 0; i--) {
    seed = (timer >> 5) + i + GfxRndSeed2;
    sy += 0x26;
    if (state != 2 && timer < 20) {
      if (frames - 1 == i && timer <= 14) {
        gfx = CsiteLargeFrames[timer];
      } else {
        gfx = GFX_ENTRY(csite3_5Ofs);
      }
      blitGfxRect(gfx, x, sy, clip, 0x10, 0);
    } else if (state >= 2) {
      if (timer <= 8) {
        gfx = CsiteLargeFrames[timer + 14];
      } else {
        gfx = GFX_ENTRY(csite4_8Ofs);
      }
      blitGfxRect(gfx, x, sy, clip, 0x10, 0);
    } else {
      if (i == 0 && ((timer - x) & 0x3F) < 0x20) {
        gfx = CsiteLargeAnim[(timer - x) & 0x3F];
      } else {
        gfx = GFX_ENTRY(csite3_5Ofs);
      }
      if (i == 0) {
        blitGfxRect(WorkerFrames6[(timer + i + GfxRndSeed2) % 14], x + 0xF, sy + 0x65, clip,
                    0x10, 1);
      }
      blitGfxRect(gfx, x, sy, clip, 0x10, 0);
      if (((timer + i + GfxRndSeed2 + x) & 0x1F) < 0x11) {
        seed = ((timer + i + GfxRndSeed2 + x) >> 5) + i + GfxRndSeed2;
        ofs = GfxRndBytes[seed & 0xFF] * 80 / 256;
        blitGfxRect(WorkerFrames5[(timer + i + GfxRndSeed2 + x) & 0x1F], x + ofs, sy + 0x40,
                    clip, 0x10, 0);
      }
      if (((timer + i - GfxRndSeed2 - x) & 0xF) < 7) {
        seed = ((timer + i - GfxRndSeed2 - x) >> 4) + i - GfxRndSeed2;
        ofs = GfxRndBytes[(seed + 0xE) & 0xFF] * 80 / 256;
        blitGfxRect(WorkerFrames4[(timer + i - GfxRndSeed2 - x) & 0xF], x + ofs, sy + 0x40,
                    clip, 0x10, 0);
      }
      blitGfxRect(WorkerFrames3[(timer + 5) % 7], x + 0xA, sy + 0x3C, clip, 0x10, 0);
      blitGfxRect(WorkerFrames3[timer % 7], x + 0xE, sy + 0x3C, clip, 0x10, 0);
      blitGfxRect(WorkerFrames3[(timer + 2) % 7], x + 0x32, sy + 0x3C, clip, 0x10, 0);
      blitGfxRect(WorkerFrames2[(timer + 3) & 7], x + 0x46, sy + 0x3C, clip, 0x10, 0);
      blitGfxRect(WorkerFrames2[timer & 7], x + 0x3C, sy + 0x3C, clip, 0x10, 0);
      blitGfxRect(WorkerFrames1[timer % 5], x + 0x28, sy + 0x3C, clip, 0x10, 0);
      blitGfxRect(WorkerFrames1[timer % 5], x + 0x40, sy + 0x3C, clip, 0x10, 0);
    }
  }
}


/* 55fe:23d8 */

/* Draw construction site `rec` with its left edge at (x,y): a 1-column site directly, wider
   sites as one or two 2-column pieces. */
void bldrec_drawSite(int x, int y, int rec, brect_t far *clip)
{
  unsigned seed;
  stgo_t far *gfx;
  int sy;
  int i;
  int ofs;
  int width;
  int frames;
  unsigned char state;
  unsigned char frame;
  unsigned timer;

  width = GRecords[rec].width;
  if (width > 1) {
    bldrec_drawLargeSite(x, y + 10, rec, clip);
    if (width >= 3) {
      bldrec_drawLargeSite(x + 0x5E, y + 10, rec, clip);
    }
  } else {
    frames = GRecords[rec].frameCount;
    timer = GRecords[rec].buildTimer;
    state = GRecords[rec].state;
    frame = GRecords[rec].frame;
    if (frame < frames) {
      frames = frame + 1;
    }
    sy = y - frames * 0x13 + 0x2A;
    x = x - 1;
    for (i = frames - 1; i >= 0; i--) {
      seed = (timer >> 5) + i + GfxRndSeed2;
      sy += 0x13;
      if (state != 2 && timer < 20) {
        if (frames - 1 == i && timer <= 12) {
          gfx = CsiteSmallFrames[timer];
        } else {
          gfx = GFX_ENTRY(csite1_12Ofs);
        }
        blitGfxRect(gfx, x, sy, clip, 0x10, 0);
      } else if (state >= 2) {
        if (timer <= 9) {
          gfx = CsiteSmallFrames[timer + 12];
        } else {
          gfx = GFX_ENTRY(csite1_22Ofs);
        }
        blitGfxRect(gfx, x, sy, clip, 0x10, 0);
      } else {
        gfx = GFX_ENTRY(csite1_12Ofs);
        if (i == 0) {
          blitGfxRect(WorkerFrames6[(timer + i + GfxRndSeed2) % 14], x + 0xF, sy + 0xF, clip,
                      0x10, 1);
        }
        blitGfxRect(gfx, x, sy, clip, 0x10, 0);
        if (((timer + i + GfxRndSeed2 + x) & 0x1F) < 0x11) {
          seed = ((timer + i + GfxRndSeed2 + x) >> 5) + i + GfxRndSeed2;
          ofs = GfxRndBytes[seed & 0xFF] * 0x25 >> 8;
          blitGfxRect(WorkerFrames5[(timer + i + GfxRndSeed2 + x) & 0x1F], x + ofs + 3, sy - 3,
                      clip, 0x10, 0);
        }
        if (((timer + i - GfxRndSeed2 - x) & 0xF) < 7) {
          seed = ((timer + i - GfxRndSeed2 - x) >> 4) + i - GfxRndSeed2;
          ofs = GfxRndBytes[(seed + 0xE) & 0xFF] * 0x25 >> 8;
          blitGfxRect(WorkerFrames4[(timer + i - GfxRndSeed2 - x) & 0xF], x + ofs + 3, sy - 3,
                      clip, 0x10, 0);
        }
        blitGfxRect(WorkerFrames3[(timer + 5) % 7], x + 5, sy - 6, clip, 0x10, 0);
        blitGfxRect(WorkerFrames3[timer % 7], x + 7, sy - 6, clip, 0x10, 0);
        blitGfxRect(WorkerFrames3[(timer + 2) % 7], x + 0x19, sy - 6, clip, 0x10, 0);
        blitGfxRect(WorkerFrames2[(timer + 3) & 7], x + 0x23, sy - 6, clip, 0x10, 0);
        blitGfxRect(WorkerFrames2[timer & 7], x + 0x1E, sy - 6, clip, 0x10, 0);
        blitGfxRect(WorkerFrames1[timer % 5], x + 0x14, sy - 6, clip, 0x10, 0);
        blitGfxRect(WorkerFrames1[timer % 5], x + 0x20, sy - 6, clip, 0x10, 0);
      }
    }
  }
}


/* 55fe:2937 */

/* Index of the record on row y whose span contains column x, or -1. */
int bldrec_findRecordAt(int x, int y)
{
  int left;
  unsigned i;

  for (i = 0; i < GRecordCount; i++) {
    if (GRecords[i].y == y) {
      left = GRecords[i].x;
      if (left + GRecords[i].width - 1 >= x && left <= x) {
        return i;
      }
    }
  }
  return -1;
}


/* 55fe:29a2 */

/* Abandon player record `rec` when only enemy units stand around it ("Construction
   abandoned."), or mark it as manned (kind bit 0) once own units are there. */
void bldrec_checkAbandoned(int rec)
{
  unsigned sides;
  int x;
  int y;
  unsigned ownMask;
  unsigned enemyMask;
  unsigned char col;
  unsigned char party;

  party = GRecords[rec].party;
  if (GLeaderSheets[party]->faction != 0) {
    return;
  }
  x = alignUp4(GRecords[rec].x);
  y = GRecords[rec].y;
  ownMask = 0x1000 << GLeaderSheets[party]->faction;
  enemyMask = 0x1000 << (GLeaderSheets[party]->faction ^ 1);
  sides = 0;
  for (col = 0; col < 4; col++) {
    sides |= GMapFlags[y][x + col - 2] & MAPF_SIDES;
  }
  if ((GRecords[rec].kind & 3) == 1 && sides == enemyMask &&
      !ovc24_cursorBattleHasFaction(x, y, GLeaderSheets[party]->faction)) {
    if (bldrec_isCursorCell(x, y)) {
      say("Construction abandoned.");
    }
    DELETE_RECORD(rec);
    bldrec_updateCursorColumns();
  } else if (!(GRecords[rec].kind & 1) && (ownMask & sides)) {
    GRecords[rec].kind |= 1;
  }
}


/* 55fe:2b82 */

void bldrec_checkAllAbandoned(void)
{
  int rec;

  for (rec = GRecordCount - 1; rec >= 0; rec--) {
    bldrec_checkAbandoned(rec);
  }
}


/* 55fe:2b9e */

/* Place a wall-like building and join it to its neighbours: link type 1 (vertical) and 2
   (horizontal) pieces become corner pieces (bldType + 1 / + 2).  Types 0x21/0x22 only fix up
   the neighbour.  Returns whether the building itself was placed. */
unsigned char bldrec_placeJoined(int x, int y, unsigned char bldType, unsigned char party)
{
  unsigned char link;
  unsigned char nbType;

  link = BuildingTypes[bldType].flags;
  if (link == 0) {
    return 0;
  }
  if (link == 1) {
    nbType = ovc45_getUnitType(x, y - 1);
    if (BuildingTypes[nbType].flags == 2) {
      bldrec_placeBuilding(x, y, bldType + 2, party);
    } else {
      bldrec_placeBuilding(x, y, bldType, party);
    }
    nbType = ovc45_getUnitType(x - 1, y);
    if (BuildingTypes[nbType].flags == 2) {
      bldrec_placeBuilding(x - 1, y, nbType + 1, party);
    }
    return 1;
  }
  if (link == 2) {
    nbType = ovc45_getUnitType(x + 1, y);
    if (BuildingTypes[nbType].flags == 1) {
      bldrec_placeBuilding(x, y, bldType + 1, party);
    } else {
      bldrec_placeBuilding(x, y, bldType, party);
    }
    nbType = ovc45_getUnitType(x, y + 1);
    if (BuildingTypes[nbType].flags == 1) {
      bldrec_placeBuilding(x, y + 1, nbType + 2, party);
    }
    return 1;
  }
  if (link == 0x21) {
    nbType = ovc45_getUnitType(x - 1, y);
    if (BuildingTypes[nbType].flags == 2) {
      bldrec_placeBuilding(x - 1, y, nbType + 1, party);
    }
    return 0;
  }
  if (link == 0x22) {
    nbType = ovc45_getUnitType(x, y + 1);
    if (BuildingTypes[nbType].flags == 1) {
      bldrec_placeBuilding(x, y + 1, nbType + 2, party);
    }
    return 0;
  }
  return 0;
}


/* 55fe:2da3 */

/* x when cell (x,y) is dry, else the first dry column of its 4-column window, else -1. */
int bldrec_findDryColumn(int x, int y)
{
  int col;
  int i;

  if (!(GMapFlags[y + 1][x] & MAPF_WATER)) {
    return x;
  }
  col = alignUp4(x);
  for (i = 0; i < 4; i++) {
    if (!(GMapFlags[y + 1][col + i - 2] & MAPF_WATER)) {
      return col + i - 2;
    }
  }
  return -1;
}


/* 55fe:2e2b */

/* bldrec_findDryColumn, falling back to x. */
int bldrec_nearestDryColumn(int x, int y)
{
  int col;

  col = bldrec_findDryColumn(x, y);
  if (col < 0) {
    col = x;
  }
  return col;
}


/* 55fe:2e4c */

/* Flood cell (x,y): entities standing there move to a dry column of the window or drown. */
void bldrec_floodCell(int x, int y)
{
  char name[80];
  char msg[80];
  int col;
  int i;
  unsigned char gindex;

  GMapFlags[y + 1][x] |= MAPF_WATER;
  for (i = EntityCount - 1; i >= 0; i--) {
    if (Entities[i].base.x != x || Entities[i].base.y != y) {
      continue;
    }
    col = bldrec_findDryColumn(x, y);
    if (col >= 0) {
      Entities[i].base.x = col;
    } else {
      gindex = Entities[i].base.gindex;
      if (AgntGs[gindex].ai == 0) {
        uiNotify(stsprintf(msg, "%s unit drowns.  (%d, %d)",
                           ovc15_capitalize(name, AgntGs[gindex].name), x, y),
                 0xA000);
      }
      ovc15_removeEntity(i);
    }
  }
}


/* 55fe:2f90 */

/* Apply the party's build bonus to record `rec`: while the party has fewer records using
   bonus type 3/2/1 (kind bits 0x10/8/4) than its leader sheet allows (buildBonusSlots),
   the record takes that bonus and `amount` shrinks to 70%/8%/90%. */
unsigned char bldrec_applyBuildBonus(unsigned char amount, unsigned char party, int rec)
{
  unsigned value;
  unsigned char used[3];
  unsigned i;

  value = amount;
  _fmemset(used, 0, sizeof(used));
  for (i = 0; i < GRecordCount; i++) {
    if (GRecords[i].party != party) {
      continue;
    }
    if (GRecords[i].kind & 4) {
      used[0]++;
    }
    if (GRecords[i].kind & 8) {
      used[1]++;
    }
    if (GRecords[i].kind & 0x10) {
      used[2]++;
    }
  }
  if (GLeaderSheets[party]->buildBonusSlots[2] > used[2]) {
    value = value * 7 / 10;
    GRecords[rec].kind |= 0x10;
  } else if (GLeaderSheets[party]->buildBonusSlots[1] > used[1]) {
    value = (value << 3) / 100;
    GRecords[rec].kind |= 8;
  } else if (GLeaderSheets[party]->buildBonusSlots[0] > used[0]) {
    value = value * 9 / 10;
    GRecords[rec].kind |= 4;
  }
  return value;
}


/* 55fe:3450 */

/* Round a column to the start (+2) of its 4-column window: (value + 2) & ~3. */
unsigned alignUp4(int value)
{
  return (value + 2) & 0xFFFC;
}
