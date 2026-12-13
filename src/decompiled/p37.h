/* Prototypes of ovc37_season. */
#ifndef P37_H
#define P37_H
bool __cdecl16far season_textMainCastle(void);
uint __cdecl16far season_textHalflingCastle(uint8_t formatIndex);
uint __cdecl16far season_checkEndGame(byte leaderIndex);
void __cdecl16far season_countPromotable(void);
void __cdecl16far season_maybePromote(void);
int __cdecl16far season_promotableThreshold(void);
char __cdecl16far season_getDifficulty(void);
uint16_t __cdecl16far calcSeasonPalette(uint8_t *srcOfs,uint16_t srcSeg,uint8_t *dstOfs,uint16_t dstSeg,uint16_t arg5,uint16_t arg6);
void __cdecl16far updSeason(void);
int __cdecl16far season_unitInsideTerritory(int unitIndex,byte partyIndex);
void __cdecl16far season_repairBuildings(byte rank);
#endif
