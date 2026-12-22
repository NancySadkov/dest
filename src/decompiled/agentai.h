/* Prototypes of agentai. */
#ifndef AGENTAI_H
#define AGENTAI_H
char ovc49_findEnemyInReach1(agnt_t far *agnt, unsigned char far *found);
char ovc49_findEnemyInReach0(agnt_t far *agnt, unsigned char far *found);
char ovc49_isSpotTaken(agnt_t far *agnt);
char ovc49_isOverWater(int16_t x);
void ovc49_thinkAgent(agnt_t far *agnt, unsigned char index);
unsigned char ovc49_isFleeing(agnt_t far *agnt);
void ovc49_fillGridCells(unsigned char value, agnt_t far *agnt);
unsigned char ovc49_pickAnimation(agnt_t far *agnt);
void ovc49_stepAgents(void);
#endif
