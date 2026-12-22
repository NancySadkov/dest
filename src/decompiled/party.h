/* Prototypes of party. */
#ifndef PARTY_H
#define PARTY_H
bool party_isSiteBuildable(int16_t x, int16_t y);
char far *party_className(byte partyIndex);
uint16_t party_applyDwarfPenalty(byte partyIndex, uint16_t value);
uint16_t party_applyRankBonus(byte partyIndex, uint16_t value);
uint16_t party_buildingFoodOutput(byte bldType, byte partyIndex, int16_t x, int16_t y);
uint16_t party_seasonalIncome(byte bldType, byte partyIndex, int16_t x, int16_t y);
void party_recomputePartyStats(byte partyIndex);
byte party_allowedUnitCount(byte partyIndex);
bool party_recruitIntoSquad(int16_t entityIndex);
void party_createUnitRecords(int16_t unitIndex, uint8_t far *outFlag, char partyIndex);
uint32_t party_expPerTick(entity_t far *entity);
byte party_bonusCode(char dir);
void party_issueWeapon(int16_t entityIndex);
void party_issueArmor(int16_t entityIndex);
void party_releasePartySlot(int16_t entityIndex);
uint32_t party_applyPercent(uint32_t value, uint16_t percent);
void upd_updateUnits(void);
bool party_isSiteClear(int16_t x, int16_t y);
bool party_cellMatchesType(int16_t x, int16_t y, byte unitType, uint16_t mask);
uint16_t party_canClearUnitCell(int16_t x, int16_t y);
uint16_t party_canClearUnitCellFor(int16_t x, int16_t y, byte partyIndex);
uint16_t party_buildingTypeAt(int16_t x, int16_t y);
bool party_testMapFlags(int16_t x, int16_t y, uint16_t mask);
bool party_flagLine(char skipCheck, int16_t x1, int16_t y1, int16_t x2, int16_t y2);
bool party_findRecordForClass(uint16_t far *xOut, uint16_t far *yOut, byte partyIndex, uint16_t mask);
byte party_findBuildSite(uint16_t far *xPtr, uint16_t far *yPtr, byte partyIndex, byte mode, byte noBuild);
uint16_t party_pickBuildingType(byte partyIndex, int16_t x, int16_t y);
void party_spawnLeaderUnit(byte partyIndex, uint8_t far *onScreen);
void party_spawnForLeaders(void);
bool party_isOnScreenRow(byte x, byte y);
bool party_isOnScreenRowNear(byte x, byte y);
#endif
