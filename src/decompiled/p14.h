/* Prototypes of ovc14_attact. */
#ifndef P14_H
#define P14_H
bool attact_twoCellsClear(int x, int y);
bool attact_cellHasFlags(int x, int y);
bool attact_isTerrainFlat(int x, int y);
bool attact_canPlaceUnit(int x, int y);
bool attact_isBlocked(int x, int y, uint8_t dir, char ignoreEdges);
bool attact_isBlockedDir(int x, int y, uint8_t dir, char ignoreEdges, char mapOnly);
int attact_countPartyUnits(uint8_t slot);
int attact_scaleToPartyUnits(int value, uint8_t slot);
void clearSquareRecords(void);
squarerec_t far *attact_lookupSquareRecord(int x, int y);
void attact_findSquareRecord(void);
void attact_refreshAgentState(void);
unsigned long attact_tickDelta(unsigned long since);
void attact_decrementCounter(uint8_t far *counter);
int attact_spareUnitSlots(int owner);
void attact_updateSquareCount(unsigned x, unsigned y, uint8_t party, uint8_t far *dirtyRows);
void attact_initEntity(int index, unsigned destX, unsigned destY, uint8_t far *dirtyRows);
void attact_reportEngagements(void);
void attact_advanceWorld(void);
void attact_updateAttractEntry(int slot, int force);
bool attact_findNearestUnit(unsigned far *found, int mode, uint8_t party, unsigned x, unsigned y);
bool attact_findFarthestOrdered(unsigned far *found, uint8_t party, unsigned x, unsigned y);
bool attact_findFarthestUnit(unsigned far *found, uint8_t party, unsigned x, unsigned y);
void attact_assignColumnTargets(squarerec_t far *rec);
uint8_t attact_statPercent(uint8_t slot);
void attact_cursorWeights(uint8_t slot, uint8_t far *top, uint8_t far *left, uint8_t far *right);
void attact_squareWeights(squarerec_t far *rec, uint8_t slot, uint8_t far *top, uint8_t far *left,
                          uint8_t far *right);
bool attact_walkAligned(int far *x, int y, uint8_t dir, char ignoreEdges);
void attact_stepRandomDir(entity_t far *e, uint8_t dir);
void attact_startTurn(void);
void attact_markCursorEntities(void);
void attact_sumCursorStrength(long far *own, long far *enemy);
void attact_sumAgentStrength(long far *own, long far *enemy);
void attact_drawTimeOfDay(void);
void attact_drawAverageBar(void);
#endif
