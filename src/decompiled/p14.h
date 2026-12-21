/* Prototypes of ovc14_attact. */
#ifndef P14_H
#define P14_H
bool attact_twoCellsClear(int16_t x, int16_t y);
bool attact_cellHasFlags(int16_t x, int16_t y);
bool attact_isTerrainFlat(int16_t x, int16_t y);
bool attact_canPlaceUnit(int16_t x, int16_t y);
bool attact_isBlocked(int16_t x, int16_t y, uint8_t dir, char ignoreEdges);
bool attact_isBlockedDir(int16_t x, int16_t y, uint8_t dir, char ignoreEdges, char mapOnly);
int16_t attact_countPartyUnits(uint8_t slot);
int16_t attact_scaleToPartyUnits(int16_t value, uint8_t slot);
void clearSquareRecords(void);
squarerec_t far *attact_lookupSquareRecord(int16_t x, int16_t y);
void attact_findSquareRecord(void);
void attact_refreshAgentState(void);
uint32_t attact_tickDelta(uint32_t since);
void attact_decrementCounter(uint8_t far *counter);
int16_t attact_spareUnitSlots(int16_t owner);
void attact_updateSquareCount(uint16_t x, uint16_t y, uint8_t party, uint8_t far *dirtyRows);
void attact_initEntity(int16_t index, uint16_t destX, uint16_t destY, uint8_t far *dirtyRows);
void attact_reportEngagements(void);
void attact_advanceWorld(void);
void attact_updateAttractEntry(int16_t slot, int16_t force);
bool attact_findNearestUnit(uint16_t far *found, int16_t mode, uint8_t party, uint16_t x, uint16_t y);
bool attact_findFarthestOrdered(uint16_t far *found, uint8_t party, uint16_t x, uint16_t y);
bool attact_findFarthestUnit(uint16_t far *found, uint8_t party, uint16_t x, uint16_t y);
void attact_assignColumnTargets(squarerec_t far *rec);
uint8_t attact_statPercent(uint8_t slot);
void attact_cursorWeights(uint8_t slot, uint8_t far *top, uint8_t far *left, uint8_t far *right);
void attact_squareWeights(squarerec_t far *rec, uint8_t slot, uint8_t far *top, uint8_t far *left,
                          uint8_t far *right);
bool attact_walkAligned(int16_t far *x, int16_t y, uint8_t dir, char ignoreEdges);
void attact_stepRandomDir(entity_t far *e, uint8_t dir);
void attact_startTurn(void);
void attact_markCursorEntities(void);
void attact_sumCursorStrength(int32_t far *own, int32_t far *enemy);
void attact_sumAgentStrength(int32_t far *own, int32_t far *enemy);
void attact_drawTimeOfDay(void);
void attact_drawAverageBar(void);
#endif
