/* Prototypes of ovc22_classes. */
#ifndef P22_H
#define P22_H
bool __cdecl16far ovc22_textArena(int x,int y);
char * __cdecl16far ovc22_className(byte partyIndex,uint16_t arg2);
uint __cdecl16far ovc22_compute1(byte partyIndex,uint value);
int __cdecl16far ovc22_applyRankBonus(byte partyIndex,int cost);
char * __cdecl16far ovc22_textPOPULATION(byte bldType,byte partyIndex,agnt_t far *agnt);
uint __cdecl16far ovc22_seasonalIncome(byte bldType,uint8_t partyIndex,agnt_t far *agnt);
void __cdecl16far ovc22_textRingProt(byte partyIndex);
uint16_t __cdecl16far ovc22_allowedUnitCount(byte partyIndex);
uint __cdecl16far ovc22_advanceEntityFrame(int entityIndex);
void __cdecl16far ovc22_createUnitRecords(int unitIndex,uint8_t *outFlag);
void __cdecl16far ovc22_applyLevelStats(entity_t *entity);
char __cdecl16far ovc22_compute3(char direction);
void __cdecl16far ovc22_assignBuildBudget(int entityIndex);
void __cdecl16far ovc22_assignBuildBudget4(int entityIndex);
void __cdecl16far ovc22_releasePartySlot(int entityIndex);
uint16_t __cdecl16far ovc22_applyPercent(uint16_t valueLo,uint16_t valueHi,int applyPercent);
void __cdecl16far upd_updateUnits(void);
bool __cdecl16far ovc22_textArena2(uint x,int y);
uint __cdecl16far ovc22_cellMatchesType(int x,int y,byte unitType,uint mask);
uint __cdecl16far ovc22_canClearUnitCell(int x,int y);
uint __cdecl16far ovc22_canClearUnitCellFor(int x,int y,byte partyIndex);
uint __cdecl16far ovc22_buildingTypeAt(int x,int y);
int __cdecl16far ovc22_testMapFlags(int x,int y,uint mask);
uint16_t __cdecl16far ovc22_flagLine(char skipCheck,int x1,int y1,int x2,int y2);
uint16_t __cdecl16far ovc22_findRecordForClass(uint16_t *xOut,uint16_t *yOut,uint8_t classIndex,uint16_t blockedFlags);
uint __cdecl16far ovc22_searchCellsAround(uint *xPtr,uint *yPtr,byte yOutOfs,byte yOutSeg,char partyIndex);
uint __cdecl16far ovc22_pickBuildingType(byte partyIndex,uint16_t x,uint16_t y);
void __cdecl16far ovc22_spawnLeaderUnit(byte partyIndex,uint8_t far *outFlag);
void __cdecl16far ovc22_spawnForLeaders(void);
char __cdecl16far ovc22_isOnScreenRow(byte x,byte y);
uint16_t __cdecl16far ovc22_isOnScreenRow2(byte x,byte y);
#endif
