/* Prototypes of agentai. */
#ifndef AGENTAI_H
#define AGENTAI_H
char agentai_findEnemyInReach1(agnt_t far *agnt, unsigned char far *found);
char agentai_findEnemyInReach0(agnt_t far *agnt, unsigned char far *found);
char agentai_isSpotTaken(agnt_t far *agnt);
char agentai_isOverWater(int16_t x);
void agentai_thinkAgent(agnt_t far *agnt, unsigned char index);
unsigned char agentai_isFleeing(agnt_t far *agnt);
void agentai_fillGridCells(unsigned char value, agnt_t far *agnt);
unsigned char agentai_pickAnimation(agnt_t far *agnt);
void agentai_stepAgents(void);
#endif
