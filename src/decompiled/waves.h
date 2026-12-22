/* Prototypes of waves. */
#ifndef WAVES_H
#define WAVES_H
unsigned char waves_difficultyFactor(void);
void waves_nextWave(unsigned char flags);
unsigned char waves_randomClassInBand(unsigned char band);
unsigned char waves_levelBand(unsigned char level);
unsigned char waves_createLeader(unsigned char gindex, uint16_t x, uint16_t y);
unsigned char waves_spawnLeaders(unsigned char gindex, int16_t count, char mode,
                                 unsigned char scatterPercent);
void waves_ditherUnitCells(int16_t centerX, int16_t centerY);
#endif
