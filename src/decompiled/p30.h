/* Prototypes of ovc30_waves. */
#ifndef P30_H
#define P30_H
unsigned char ovc30_difficultyFactor(void);
void ovc30_nextWave(unsigned char flags);
unsigned char ovc30_randomClassInBand(unsigned char band);
unsigned char ovc30_levelBand(unsigned char level);
unsigned char ovc30_createLeader(unsigned char gindex, uint16_t x, uint16_t y);
unsigned char ovc30_spawnLeaders(unsigned char gindex, int16_t count, char mode,
                                 unsigned char scatterPercent);
void ovc30_ditherUnitCells(int16_t centerX, int16_t centerY);
#endif
