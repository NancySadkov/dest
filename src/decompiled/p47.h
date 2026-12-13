/* Prototypes of ovc47_constrct. */
#ifndef P47_H
#define P47_H
void constrct_spawnUnits(void);
void land_info(char col);
int constrct_trainingBonus(void);
void constrct_buildingMenu(unsigned char col, unsigned char far *dirty, int entityIdx, int mapX,
                           int mapY, unsigned char canChangeParty);
void constrct_rewardStrongholdCapture(unsigned char leader, int entityIdx);
unsigned char constrct_needsHomedUnit(int unitIdx);
#endif
