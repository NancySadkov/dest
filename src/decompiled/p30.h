/* Prototypes of ovc30_waves. */
#ifndef P30_H
#define P30_H
unsigned char ovc30_difficultyFactor(void);
void ovc30_nextWave(unsigned char flags);
unsigned char ovc30_randomClassInBand(unsigned char band);
unsigned char ovc30_levelBand(unsigned char level);
unsigned char ovc30_createLeader(unsigned char gindex, unsigned x, unsigned y);
unsigned char ovc30_spawnLeaders(unsigned char gindex, int count, char mode,
                                 unsigned char scatterPercent);
void ovc30_ditherUnitCells(int centerX, int centerY);
#endif
