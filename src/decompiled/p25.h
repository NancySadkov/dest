/* Prototypes of ovc25_intel. */
#ifndef P25_H
#define P25_H
int ovc25_findFreeEntity(char party, int x, int y, int destX, int destY);
int ovc25_placePartyAt(char party, unsigned char count, int destX, int destY, int x, int y);
char ovc25_findNearestUnit(unsigned far *found, char includeReserved, char party, int x, int y);
void ovc25_gatherUnits(char party, unsigned char count, int destX, int destY, char reserve);
void ovc25_sendUnits(char party, unsigned char count, int destX, int destY);
char ovc25_findPlaceableCell(int far *x, int far *y);
void ovc25_releaseUnits(char party);
void ovc25_runLeaderAi(void);
char ovc25_hasBuildingNear(int x, int y);
int ovc25_countFriendlyAt(int x, int y, unsigned char faction, unsigned char far *targeted);
void ovc25_spreadUnits(void);
void ovc25_attackingNotice(unsigned char leader);
int ovc25_classRating(unsigned char gindex);
void ovc25_intelAttackingNotice(unsigned char leader);
void ovc25_tickCountdown(int leader);
#endif
