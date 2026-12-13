/* Prototypes of ovc25_intel. */
#ifndef P25_H
#define P25_H
uint __cdecl16far ovc25_findFreeEntity(char partyIndex,uint16_t x,uint16_t y,uint16_t destX,uint16_t destY);
uint16_t __cdecl16far ovc25_placePartyAt(char partyIndex,byte count,uint16_t destX,uint16_t destY,uint16_t x,uint16_t y);
bool __cdecl16far ovc25_textArena(uint *foundIndexOut,char includeFlag8,uint16_t partyIndex,int x);
void __cdecl16far ovc25_fillColumn(char partyIndex,byte count,uint16_t destX,uint16_t destY,char setFlag8);
void __cdecl16far ovc25_countAtColumn(char partyIndex,byte count,uint16_t destX,uint16_t destY);
uint __cdecl16far ovc25_findUnitCell(int *x,uint *y);
void __cdecl16far ovc25_clearEntityFlag(char partyIndex);
void __cdecl16far ovc25_spyReportNotice(void);
uint __cdecl16far ovc25_hasBuildingNear(uint16_t x,int y);
int __cdecl16far ovc25_countAtColumnExcluding(uint16_t x,uint16_t y,char excluded,uint8_t *foundFlag);
void __cdecl16far ovc25_clearEntityFlags(void);
void ovc25_claimCell(void);
void ovc25_claimFromNeighbour(void);
void ovc25_claimNearestCell(void);
void __cdecl16far OVC25_5b66_131f_entry(void);
void __cdecl16far ovc25_attackingNotice(byte partyIndex);
int __cdecl16far ovc25_compute1(byte gindex);
void __cdecl16far ovc25_intelAttackingNotice(byte partyIndex);
void __cdecl16far ovc25_tickCountdown(int partyIndex);
#endif
