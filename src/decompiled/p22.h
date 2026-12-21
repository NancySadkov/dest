/* Prototypes of ovc22_classes. */
#ifndef P22_H
#define P22_H
bool ovc22_isSiteBuildable(int16_t x, int16_t y);
char far *ovc22_className(byte partyIndex);
uint16_t ovc22_applyDwarfPenalty(byte partyIndex, uint16_t value);
uint16_t ovc22_applyRankBonus(byte partyIndex, uint16_t value);
uint16_t ovc22_buildingFoodOutput(byte bldType, byte partyIndex, int16_t x, int16_t y);
uint16_t ovc22_seasonalIncome(byte bldType, byte partyIndex, int16_t x, int16_t y);
void ovc22_recomputePartyStats(byte partyIndex);
byte ovc22_allowedUnitCount(byte partyIndex);
bool ovc22_recruitIntoSquad(int16_t entityIndex);
void ovc22_createUnitRecords(int16_t unitIndex, uint8_t far *outFlag, char partyIndex);
uint32_t ovc22_expPerTick(entity_t far *entity);
byte ovc22_bonusCode(char dir);
void ovc22_issueWeapon(int16_t entityIndex);
void ovc22_issueArmor(int16_t entityIndex);
void ovc22_releasePartySlot(int16_t entityIndex);
uint32_t ovc22_applyPercent(uint32_t value, uint16_t percent);
void upd_updateUnits(void);
bool ovc22_isSiteClear(int16_t x, int16_t y);
bool ovc22_cellMatchesType(int16_t x, int16_t y, byte unitType, uint16_t mask);
uint16_t ovc22_canClearUnitCell(int16_t x, int16_t y);
uint16_t ovc22_canClearUnitCellFor(int16_t x, int16_t y, byte partyIndex);
uint16_t ovc22_buildingTypeAt(int16_t x, int16_t y);
bool ovc22_testMapFlags(int16_t x, int16_t y, uint16_t mask);
bool ovc22_flagLine(char skipCheck, int16_t x1, int16_t y1, int16_t x2, int16_t y2);
bool ovc22_findRecordForClass(uint16_t far *xOut, uint16_t far *yOut, byte partyIndex, uint16_t mask);
byte ovc22_findBuildSite(uint16_t far *xPtr, uint16_t far *yPtr, byte partyIndex, byte mode, byte noBuild);
uint16_t ovc22_pickBuildingType(byte partyIndex, int16_t x, int16_t y);
void ovc22_spawnLeaderUnit(byte partyIndex, uint8_t far *onScreen);
void ovc22_spawnForLeaders(void);
bool ovc22_isOnScreenRow(byte x, byte y);
bool ovc22_isOnScreenRowNear(byte x, byte y);
#endif
