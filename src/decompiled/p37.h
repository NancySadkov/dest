/* Prototypes of ovc37_season. */
#ifndef P37_H
#define P37_H
char __cdecl16far season_rivalsDefeated(void);
char __cdecl16far season_textHalflingCastle(unsigned char formatIndex);
char __cdecl16far season_checkEndGame(unsigned char leaderIndex);
void __cdecl16far season_countPromotable(void);
void __cdecl16far season_maybePromote(void);
int16_t __cdecl16far season_promotableThreshold(void);
unsigned char __cdecl16far season_getDifficulty(void);
cte_t far * __cdecl16far calcSeasonPalette(void far *src, unsigned char far *dst);
void __cdecl16far updSeason(void);
char __cdecl16far season_unitInsideTerritory(int16_t unitIndex, unsigned char leader);
void __cdecl16far season_repairBuildings(unsigned char rank);
#endif
