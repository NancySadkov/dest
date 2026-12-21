/* Prototypes of ovc47_constrct. */
#ifndef P47_H
#define P47_H
void constrct_spawnUnits(void);
void land_info(char col);
int16_t constrct_trainingBonus(void);
void constrct_buildingMenu(unsigned char col, unsigned char far *dirty, int16_t entityIdx, int16_t mapX,
                           int16_t mapY, unsigned char canChangeParty);
void constrct_rewardStrongholdCapture(unsigned char leader, int16_t entityIdx);
unsigned char constrct_needsHomedUnit(int16_t unitIdx);
#endif
