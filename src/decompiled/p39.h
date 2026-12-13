/* Prototypes of ovc39_archive. */
#ifndef P39_H
#define P39_H
char far *ovc39_loadTextFile(unsigned char fileId);
char far *ovc39_lordOrLady(void);
int ovc39_findBuildingAt(int x, int y);
void ovc39_showAdvisorReport(unsigned char partyIndex);
#endif
