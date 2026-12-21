/* Prototypes of ovc39_archive. */
#ifndef P39_H
#define P39_H
char far *ovc39_loadTextFile(unsigned char fileId);
char far *ovc39_lordOrLady(void);
int16_t ovc39_findBuildingAt(int16_t x, int16_t y);
void ovc39_showAdvisorReport(unsigned char partyIndex);
#endif
