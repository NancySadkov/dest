/* Prototypes of ovc18_leaderview. */
#ifndef P18_H
#define P18_H
void __cdecl16far ovc18_blitTriangles(void);
void __cdecl16far ovc18_blitPanelIfNotRunning(void);
void __cdecl16far ovc18_showLeaderView(void);
uint8_t * __cdecl16far ovc18_spawnClassAgent(uint16_t x,uint16_t y,uint16_t destX,uint16_t destY,uint8_t classStr,uint8_t partyIndex,uint16_t mode);
char * __cdecl16far ovc18_textTypeLen(uint8_t partyIndex,uint16_t destX,uint16_t destY,uint8_t mode);
void __cdecl16far ovc18_checkFortressPlacement(char strongholdKind);
bool __cdecl16far ovc18_textArena(uint16_t x,uint16_t y);
byte __cdecl16far ovc18_canPlaceUnit(void);
#endif
