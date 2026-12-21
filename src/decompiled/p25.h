/* Prototypes of ovc25_intel. */
#ifndef P25_H
#define P25_H
int16_t ovc25_findFreeEntity(char party, int16_t x, int16_t y, int16_t destX, int16_t destY);
int16_t ovc25_placePartyAt(char party, unsigned char count, int16_t destX, int16_t destY, int16_t x, int16_t y);
char ovc25_findNearestUnit(uint16_t far *found, char includeReserved, char party, int16_t x, int16_t y);
void ovc25_gatherUnits(char party, unsigned char count, int16_t destX, int16_t destY, char reserve);
void ovc25_sendUnits(char party, unsigned char count, int16_t destX, int16_t destY);
char ovc25_findPlaceableCell(int16_t far *x, int16_t far *y);
void ovc25_releaseUnits(char party);
void ovc25_runLeaderAi(void);
char ovc25_hasBuildingNear(int16_t x, int16_t y);
int16_t ovc25_countFriendlyAt(int16_t x, int16_t y, unsigned char faction, unsigned char far *targeted);
void ovc25_spreadUnits(void);
void ovc25_attackingNotice(unsigned char leader);
int16_t ovc25_classRating(unsigned char gindex);
void ovc25_intelAttackingNotice(unsigned char leader);
void ovc25_tickCountdown(int16_t leader);
#endif
