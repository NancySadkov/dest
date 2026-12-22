/* Prototypes of leader. */
#ifndef LEADER_H
#define LEADER_H
void leader_blitTriangles(void);
void leader_blitPanelIfNotRunning(void);
void leader_showLeaderView(void);
void spawnLeaderEscort(int16_t x, int16_t y, int16_t destX, int16_t destY, unsigned char tier,
                       unsigned char partyIndex, unsigned char mode);
void spawnLeaderParty(unsigned char partyIndex, int16_t destX, int16_t destY, unsigned char mode);
void placeStronghold(char kind);
uint16_t setCellUnit(int16_t x, int16_t y, unsigned char bldType, unsigned char unitType);
bool isEntityAtCell(int16_t x, int16_t y);
bool canPlaceStronghold(void);
#endif
