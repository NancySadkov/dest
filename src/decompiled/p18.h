/* Prototypes of ovc18_leaderview. */
#ifndef P18_H
#define P18_H
void ovc18_blitTriangles(void);
void ovc18_blitPanelIfNotRunning(void);
void ovc18_showLeaderView(void);
void spawnLeaderEscort(int x, int y, int destX, int destY, unsigned char tier,
                       unsigned char partyIndex, unsigned char mode);
void spawnLeaderParty(unsigned char partyIndex, int destX, int destY, unsigned char mode);
void placeStronghold(char kind);
unsigned setCellUnit(int x, int y, unsigned char bldType, unsigned char unitType);
bool isEntityAtCell(int x, int y);
bool canPlaceStronghold(void);
#endif
