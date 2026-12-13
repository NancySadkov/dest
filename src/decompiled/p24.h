/* Prototypes of ovc24_entities. */
#ifndef P24_H
#define P24_H
void __cdecl16far ovc24_flagSharedCells(void);
char __cdecl16far ovc24_adjustedLevel(int entityIndex);
void __cdecl16far ovc24_textKill(uint entityIndex);
void __cdecl16far ovc24_removeOtherEntities(uint8_t far *reportedOut);
uint16_t __cdecl16far ovc24_unitAtLeader(byte leaderIndex);
void __cdecl16far ovc24_checkStrongholds(void);
void __cdecl16far ovc24_stepEntity(int entityIndex);
void __cdecl16far ovc24_nearestToLeader(byte leaderIndex);
void __cdecl16far ovc24_intelUnitReport(int entityIndex);
bool __cdecl16far ovc24_textArena(uint16_t x,uint y,char faction);
#endif
