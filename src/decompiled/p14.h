/* Prototypes of ovc14_attact. */
#ifndef P14_H
#define P14_H
uint __cdecl16far attact_twoCellsClear(uint x,int y,uint16_t arg3);
uint __cdecl16far attact_cellHasFlags(int x,int y);
uint __cdecl16far attact_isTerrainFlat(int x,int y);
uint16_t __cdecl16far attact_canPlaceUnit(int x,int y);
uint __cdecl16far attact_isBlocked(int x,int y,byte dir,char ignoreBlocked);
uint __cdecl16far attact_isBlockedDir(int x,int y,byte dir,char ignoreBlocked,char directionOnly);
int __cdecl16far attact_countPartyUnits(byte menuIndex);
uint16_t __cdecl16far attact_textAbnormalProgramTermination(uint16_t value,uint8_t partyIndex);
void __cdecl16far clearSquareRecords(void);
int __cdecl16far attact_lookupSquareRecord(int x,int y);
void __cdecl16far attact_findSquareRecord(void);
void __cdecl16far attact_decrementCounter(char far *counter);
int __cdecl16far attact_spareUnitSlots(int ownerIndex);
void __cdecl16far attact_updateSquareCount(uint16_t x,uint16_t y,char partyIndex,uint32_t flags,uint16_t arg5);
void __cdecl16far attact_initEntity(int entityIndex,uint16_t destX,uint16_t destY,uint16_t flagsOfs,uint16_t flagsSeg);
void __stdcall16far attact_reportEngagements(void);
void __cdecl16far attact_advanceWorld(void);
void __cdecl16far attact_updateAttractEntry(int itemIndex,int force);
bool __cdecl16far attact_textArena(uint16_t *foundIndexOut,int mode,uint8_t partyIndex,uint16_t x,uint16_t y);
bool __cdecl16far attact_textArena2(uint *foundIndexOut,uint16_t partyIndex,uint16_t x);
bool __cdecl16far attact_textArena3(uint far *foundIndexOut, uint16_t partyIndex, int x, int y);
void __cdecl16far attact_assignColumnTargets(uint16_t far *value);
uint16_t __cdecl16far attact_statPercent(uint8_t menuIndex);
void __cdecl16far attact_compute2(uint16_t menuIndex,far_t pctOut,far_t remainderOut,far_t partOut);
void __cdecl16far attact_compute3(far_t table,uint16_t index,far_t pctOut,far_t remainderOut,far_t partOut);
uint __cdecl16far attact_walkAligned(int *xPtr,int y,uint8_t dir);
void __cdecl16far attact_stepRandomDir(agnt_t far *agnt,byte dir,uint16_t arg3,uint16_t arg4);
void __cdecl16far attact_startTurn(void);
void __cdecl16far attact_markCursorEntities(void);
void __cdecl16far attact_sumCursorStrength(uint16_t *sum,uint16_t *enemySum);
void __cdecl16far attact_sumAgentStrength(uint16_t *sum,uint16_t *enemySum);
void __cdecl16far attact_drawTimeOfDay(void);
void __cdecl16far attact_drawAverageBar(void);
#endif
