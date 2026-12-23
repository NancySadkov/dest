/*
 * save.c, overlay 19 - saving, loading and deleting saved games.
 * original: 49fd:0000 - 49fd:0f6a (8 functions)
 *
 * A save file ("<workdir>save.NNN") is the 40-byte version banner SaveHeader points at, a
 * straight sequence of raw memory blocks (map grids, entities, square records, leader sheets,
 * records, units and the scalar game state), and the banner again, so a truncated file is
 * detected on load.  stSave and stLoad must keep the two block lists in the same order.
 */
#include "recovered.h"

#define SAVE_HEADER_LEN   0x28              /* the version banner, written first and last */
#define LEADER_SHEET_SIZE 0xae              /* the part of a char_sheet_t that is saved */
#define GRID_BYTES        0x4560            /* GUnitGrid / GMapFlags: 148 x 60 words */
#define CELL_BYTES        0x22b0            /* GMapCells: 148 x 60 bytes */
#define SCREEN_SEG        0xa000

/* The far pointer stored in a far_t. */
#define FAR_PTR_AT(v) (*(void far * far *)&(v))


/* 49fd:0000 */

/* read() exactly `count` bytes; whether it succeeded. */
unsigned char save_readBlock(int16_t handle, void far *buf, uint16_t count)
{
  int16_t got;

  if (count == 0) {
    return 1;
  }
  got = read(handle, buf, count);
  if (got != count) {
    return 0;
  }
  return 1;
}


/* 49fd:0035 */

/* Post-load fix-ups: a saved entity whose animation frame is out of range means the file is
   corrupt (fatal).  Rebuild the direction flags around every placed wall-like building,
   recount engagements and promotions, reload the seasonal palette and re-map the party slots. */
void save_rebuildAfterLoad(void)
{
  unsigned char palette[0x300];
  void far *gfx;
  uint16_t i;
  int16_t badFrames;

  badFrames = 0;
  for (i = 0; i < EntityCount; i++) {
    if (Entities[i].troops > 100) {
      Entities[i].troops = 0xf;
      badFrames++;
    }
  }
  if (badFrames != 0) {
    stExit(0x4d);
  }
  for (i = 0xf8; i < GUnitCount; i++) {
    if (BuildingTypes[GUnits[i].bldType].flags & 3) {
      bldrec_updateLinkFlags(GUnits[i].x, GUnits[i].y);
      bldrec_updateLinkFlags(GUnits[i].x - 1, GUnits[i].y);
      bldrec_updateLinkFlags(GUnits[i].x, GUnits[i].y + 1);
    }
  }
  attact_reportEngagements();
  season_countPromotable();
  gfx = stshLoadGfx(FAR_PTR_AT(Lbm_nwpanel1));
  calcSeasonPalette(gfx, palette);
  vgaSetPalette8bit(palette);
  manage_mapPartySlots();
  strongholdCheckPending = 0;
}


/* 49fd:01da */

/* Load a saved game from the open file `handle` (negative: open failed).  Returns 1 on
   success; on failure "Load Error" is shown unless suppressLoadError is set. */
unsigned char stLoad(int16_t handle)
{
  char header[SAVE_HEADER_LEN];
  int16_t i;

  stop_audio();
  drawTextAt("Loading...", SCREEN_SEG);
  if (handle < 0) {
    goto failed;
  }
  SaveAuto = 0;
  AgntFlag1 = 0;
  freeGameResources();
  if (!save_readBlock(handle, header, SAVE_HEADER_LEN)) goto failed;
  if (strcmp(header, SaveHeader) != 0) goto failed;
  if (!save_readBlock(handle, GUnitGrid, GRID_BYTES)) goto failed;
  if (!save_readBlock(handle, GMapFlags, GRID_BYTES)) goto failed;
  if (!save_readBlock(handle, GMapCells, CELL_BYTES)) goto failed;
  if (!save_readBlock(handle, &GViewMapX, 2)) goto failed;
  if (!save_readBlock(handle, &GViewMapY, 2)) goto failed;
  if (!save_readBlock(handle, &EntityCount, 2)) goto failed;
  if (!save_readBlock(handle, Entities, EntityCount * sizeof(entity_t))) goto failed;
  if (!save_readBlock(handle, &SquareRecCount, 2)) goto failed;
  if (!save_readBlock(handle, SquareRecs, SquareRecCount * sizeof(squarerec_t))) goto failed;
  if (!save_readBlock(handle, &GLeaderCount, 1)) goto failed;
  for (i = 0; i < GLeaderCount; i++) {
    GLeaderSheets[i] = stshAlloc(LEADER_SHEET_SIZE);
    if (!save_readBlock(handle, GLeaderSheets[i], LEADER_SHEET_SIZE)) goto failed;
  }
  if (!save_readBlock(handle, &TimerSeed, 4)) goto failed;
  if (!save_readBlock(handle, &CurPartySlot, 1)) goto failed;
  if (!save_readBlock(handle, &PartyCount, 1)) goto failed;
  if (!save_readBlock(handle, &GRecordCount, 2)) goto failed;
  if (!save_readBlock(handle, GRecords, GRecordCount * sizeof(grec_t))) goto failed;
  if (!save_readBlock(handle, &GUnitCount, 2)) goto failed;
  if (!save_readBlock(handle, GUnits, GUnitCount * sizeof(unit_t))) goto failed;
  if (!save_readBlock(handle, &MessageDelay, 1)) goto failed;
  if (!save_readBlock(handle, &worldIndex, 1)) goto failed;
  if (!save_readBlock(handle, &spyReportTimer, 1)) goto failed;
  if (!save_readBlock(handle, &seasonTimer, 1)) goto failed;
  if (!save_readBlock(handle, &tickCountLo, 4)) goto failed;
  if (!save_readBlock(handle, &PlayerIndex, 1)) goto failed;
  if (!save_readBlock(handle, &PartySize, 1)) goto failed;
  if (!save_readBlock(handle, &unitUpdateTimer, 1)) goto failed;
  if (!save_readBlock(handle, &messageDelayTicks, 1)) goto failed;
  if (!save_readBlock(handle, &GameTick, 2)) goto failed;
  if (!save_readBlock(handle, &Difficulty, 1)) goto failed;
  if (!save_readBlock(handle, lowIntelEnemies, 1)) goto failed;
  if (!save_readBlock(handle, medIntelEnemies, 1)) goto failed;
  if (!save_readBlock(handle, highIntelEnemies, 1)) goto failed;
  if (!save_readBlock(handle, secondWaveSize, 1)) goto failed;
  if (!save_readBlock(handle, promotionBandUsed, 2)) goto failed;
  if (!save_readBlock(handle, &promotionCount, 1)) goto failed;
  if (!save_readBlock(handle, &strongholdsDestroyed, 2)) goto failed;
  if (!save_readBlock(handle, &GHighScoreSaved, 1)) goto failed;
  if (!save_readBlock(handle, &GPaused, 1)) goto failed;
  if (!save_readBlock(handle, &GCommonFund, 4)) goto failed;
  if (!save_readBlock(handle, &GGameInProgress, 1)) goto failed;
  if (!save_readBlock(handle, &GSeason, 1)) goto failed;
  if (!save_readBlock(handle, &GTimeLo, 2)) goto failed;
  if (!save_readBlock(handle, &seasonGroupBase, 1)) goto failed;
  if (!save_readBlock(handle, &GWantsExit2, 1)) goto failed;
  if (!save_readBlock(handle, &PlayerCount, 1)) goto failed;
  if (!save_readBlock(handle, &GYear, 2)) goto failed;
  if (!save_readBlock(handle, &GSeed, 4)) goto failed;
  if (!save_readBlock(handle, &ListCount, 1)) goto failed;
  if (!save_readBlock(handle, LeaderSpawnUnits, sizeof(LeaderSpawnUnits))) goto failed;
  if (!save_readBlock(handle, header, SAVE_HEADER_LEN)) goto failed;
  if (strcmp(header, SaveHeader) != 0) goto failed;
  drawTextAt("Load complete.", SCREEN_SEG);
  SaveAuto = 1;
  battle_markEngagedEntities();
  save_rebuildAfterLoad();
  return 1;

failed:
  if (!suppressLoadError) {
    drawTextAt("Load Error", SCREEN_SEG);
  }
  return 0;
}


/* 49fd:081e */

/* Load save slot `slot` from the work directory. */
unsigned char save_loadGameFile(unsigned char slot)
{
  int16_t handle;
  unsigned char ok;

  handle = open_wait_unlock_and_disk(fmVsprintf("%ssave.%03d", GWorkDir, slot));
  ok = stLoad(handle);
  close(handle);
  return ok;
}


/* 49fd:0863 */

/* Load the saved game embedded in STRONG.DAT (the demo), at the offset stored in the
   cred03Cut3 resource record. */
unsigned char save_loadArchiveGame(void)
{
  int16_t handle;
  unsigned char ok;

  if (StshHandles[0] >= 0) {
    handle = StshHandles[0];
  } else {
    handle = open_wait_unlock_and_disk(StshNames[STASH_STRONG_DAT]);
  }
  lseek(handle, ((cte_t far *)FAR_PTR_AT(cred03Cut3Ofs))->u.ofs, SEEK_SET);
  ok = stLoad(handle);
  if (StshHandles[0] < 0) {
    close(handle);
  }
  return ok;
}


/* 49fd:08da */

/* write() exactly `count` bytes; whether it succeeded. */
unsigned char save_writeBlock(int16_t handle, void far *buf, uint16_t count)
{
  int16_t put;

  if (count == 0) {
    return 1;
  }
  put = write(handle, buf, count);
  if (put != count) {
    return 0;
  }
  return 1;
}


/* 49fd:090f */

/* Save the game to slot `slot`.  On a write error the partial file is deleted.  Returns 1 on
   success. */
unsigned char stSave(unsigned char slot)
{
  int16_t handle;
  int16_t i;

  drawTextAt("Saving...", SCREEN_SEG);
  stop_audio();
  handle = creat_wait_unlock_and_disk(fmVsprintf("%ssave.%03d", GWorkDir, slot));
  if (handle < 0) {
    goto failed;
  }
  if (!save_writeBlock(handle, SaveHeader, SAVE_HEADER_LEN)) goto write_failed;
  if (!save_writeBlock(handle, GUnitGrid, GRID_BYTES)) goto write_failed;
  if (!save_writeBlock(handle, GMapFlags, GRID_BYTES)) goto write_failed;
  if (!save_writeBlock(handle, GMapCells, CELL_BYTES)) goto write_failed;
  if (!save_writeBlock(handle, &GViewMapX, 2)) goto write_failed;
  if (!save_writeBlock(handle, &GViewMapY, 2)) goto write_failed;
  if (!save_writeBlock(handle, &EntityCount, 2)) goto write_failed;
  if (!save_writeBlock(handle, Entities, EntityCount * sizeof(entity_t))) goto write_failed;
  if (!save_writeBlock(handle, &SquareRecCount, 2)) goto write_failed;
  if (!save_writeBlock(handle, SquareRecs, SquareRecCount * sizeof(squarerec_t))) goto write_failed;
  if (!save_writeBlock(handle, &GLeaderCount, 1)) goto write_failed;
  for (i = 0; i < GLeaderCount; i++) {
    if (!save_writeBlock(handle, GLeaderSheets[i], LEADER_SHEET_SIZE)) goto write_failed;
  }
  if (!save_writeBlock(handle, &TimerSeed, 4)) goto write_failed;
  if (!save_writeBlock(handle, &CurPartySlot, 1)) goto write_failed;
  if (!save_writeBlock(handle, &PartyCount, 1)) goto write_failed;
  if (!save_writeBlock(handle, &GRecordCount, 2)) goto write_failed;
  if (!save_writeBlock(handle, GRecords, GRecordCount * sizeof(grec_t))) goto write_failed;
  if (!save_writeBlock(handle, &GUnitCount, 2)) goto write_failed;
  if (!save_writeBlock(handle, GUnits, GUnitCount * sizeof(unit_t))) goto write_failed;
  if (!save_writeBlock(handle, &MessageDelay, 1)) goto write_failed;
  if (!save_writeBlock(handle, &worldIndex, 1)) goto write_failed;
  if (!save_writeBlock(handle, &spyReportTimer, 1)) goto write_failed;
  if (!save_writeBlock(handle, &seasonTimer, 1)) goto write_failed;
  if (!save_writeBlock(handle, &tickCountLo, 4)) goto write_failed;
  if (!save_writeBlock(handle, &PlayerIndex, 1)) goto write_failed;
  if (!save_writeBlock(handle, &PartySize, 1)) goto write_failed;
  if (!save_writeBlock(handle, &unitUpdateTimer, 1)) goto write_failed;
  if (!save_writeBlock(handle, &messageDelayTicks, 1)) goto write_failed;
  if (!save_writeBlock(handle, &GameTick, 2)) goto write_failed;
  if (!save_writeBlock(handle, &Difficulty, 1)) goto write_failed;
  if (!save_writeBlock(handle, lowIntelEnemies, 1)) goto write_failed;
  if (!save_writeBlock(handle, medIntelEnemies, 1)) goto write_failed;
  if (!save_writeBlock(handle, highIntelEnemies, 1)) goto write_failed;
  if (!save_writeBlock(handle, secondWaveSize, 1)) goto write_failed;
  if (!save_writeBlock(handle, promotionBandUsed, 2)) goto write_failed;
  if (!save_writeBlock(handle, &promotionCount, 1)) goto write_failed;
  if (!save_writeBlock(handle, &strongholdsDestroyed, 2)) goto write_failed;
  if (!save_writeBlock(handle, &GHighScoreSaved, 1)) goto write_failed;
  if (!save_writeBlock(handle, &GPaused, 1)) goto write_failed;
  if (!save_writeBlock(handle, &GCommonFund, 4)) goto write_failed;
  if (!save_writeBlock(handle, &GGameInProgress, 1)) goto write_failed;
  if (!save_writeBlock(handle, &GSeason, 1)) goto write_failed;
  if (!save_writeBlock(handle, &GTimeLo, 2)) goto write_failed;
  if (!save_writeBlock(handle, &seasonGroupBase, 1)) goto write_failed;
  if (!save_writeBlock(handle, &GWantsExit2, 1)) goto write_failed;
  if (!save_writeBlock(handle, &PlayerCount, 1)) goto write_failed;
  if (!save_writeBlock(handle, &GYear, 2)) goto write_failed;
  if (!save_writeBlock(handle, &GSeed, 4)) goto write_failed;
  if (!save_writeBlock(handle, &ListCount, 1)) goto write_failed;
  if (!save_writeBlock(handle, LeaderSpawnUnits, sizeof(LeaderSpawnUnits))) goto write_failed;
  if (!save_writeBlock(handle, SaveHeader, SAVE_HEADER_LEN)) goto write_failed;
  close(handle);
  drawTextAt("Save complete.", SCREEN_SEG);
  return 1;

write_failed:
  close(handle);
  unlink(fmVsprintf("%ssave.%03d", GWorkDir, slot));
failed:
  drawTextAt("Save Error", SCREEN_SEG);
  return 0;
}


/* 49fd:0f26 */

/* Delete save slot `slot`. */
void save_deleteGameFile(unsigned char slot)
{
  drawTextAt("Deleting...", SCREEN_SEG);
  unlink(fmVsprintf("%ssave.%03d", GWorkDir, slot));
  drawTextAt("Delete complete.", SCREEN_SEG);
}
