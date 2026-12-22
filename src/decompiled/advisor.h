/* Prototypes of advisor. */
#ifndef ADVISOR_H
#define ADVISOR_H
char far *advisor_loadTextFile(unsigned char fileId);
char far *advisor_lordOrLady(void);
int16_t advisor_findBuildingAt(int16_t x, int16_t y);
void advisor_showAdvisorReport(unsigned char partyIndex);
#endif
