/* Prototypes of ovc22_classes. */
#ifndef P22_H
#define P22_H
bool ovc22_isSiteBuildable(int x, int y);
char far *ovc22_className(byte partyIndex);
uint ovc22_applyDwarfPenalty(byte partyIndex, uint value);
uint ovc22_applyRankBonus(byte partyIndex, uint value);
uint ovc22_buildingFoodOutput(byte bldType, byte partyIndex, int x, int y);
uint ovc22_seasonalIncome(byte bldType, byte partyIndex, int x, int y);
void ovc22_recomputePartyStats(byte partyIndex);
byte ovc22_allowedUnitCount(byte partyIndex);
bool ovc22_recruitIntoSquad(int entityIndex);
void ovc22_createUnitRecords(int unitIndex, uint8_t far *outFlag, char partyIndex);
unsigned long ovc22_expPerTick(entity_t far *entity);
byte ovc22_wrapDirection(char dir);
void ovc22_assignBuildBudget(int entityIndex);
void ovc22_assignBuildBudget4(int entityIndex);
void ovc22_releasePartySlot(int entityIndex);
unsigned long ovc22_applyPercent(unsigned long value, uint percent);
void upd_updateUnits(void);
bool ovc22_isSiteClear(int x, int y);
bool ovc22_cellMatchesType(int x, int y, byte unitType, uint mask);
uint ovc22_canClearUnitCell(int x, int y);
uint ovc22_canClearUnitCellFor(int x, int y, byte partyIndex);
uint ovc22_buildingTypeAt(int x, int y);
bool ovc22_testMapFlags(int x, int y, uint mask);
bool ovc22_flagLine(char skipCheck, int x1, int y1, int x2, int y2);
bool ovc22_findRecordForClass(uint far *xOut, uint far *yOut, byte partyIndex, uint mask);
byte ovc22_findBuildSite(uint far *xPtr, uint far *yPtr, byte partyIndex, byte mode, byte noBuild);
uint ovc22_pickBuildingType(byte partyIndex, int x, int y);
void ovc22_spawnLeaderUnit(byte partyIndex, uint8_t far *onScreen);
void ovc22_spawnForLeaders(void);
bool ovc22_isOnScreenRow(byte x, byte y);
bool ovc22_isOnScreenRow2(byte x, byte y);
#endif
