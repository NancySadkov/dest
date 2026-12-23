/* Prototypes of intel. */
#ifndef INTEL_H
#define INTEL_H
int16_t intel_findFreeEntity(char party, int16_t x, int16_t y, int16_t destX, int16_t destY);
int16_t intel_placePartyAt(char party, unsigned char count, int16_t destX, int16_t destY, int16_t x, int16_t y);
char intel_findNearestUnit(uint16_t far *found, char includeReserved, char party, int16_t x, int16_t y);
void intel_gatherUnits(char party, unsigned char count, int16_t destX, int16_t destY, char reserve);
void intel_sendUnits(char party, unsigned char count, int16_t destX, int16_t destY);
char intel_findPlaceableCell(int16_t far *x, int16_t far *y);
void intel_releaseUnits(char party);
void intel_runLeaderAi(void);
char intel_hasBuildingNear(int16_t x, int16_t y);
int16_t intel_countFriendlyAt(int16_t x, int16_t y, unsigned char faction, unsigned char far *targeted);
void intel_spreadUnits(void);
void intel_attackingNotice(unsigned char leader);
int16_t intel_classRating(unsigned char gindex);
void intel_intelAttackingNotice(unsigned char leader);
void intel_tickCountdown(int16_t leader);
#endif
