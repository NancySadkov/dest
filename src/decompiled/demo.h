/* Prototypes of demo. */
#ifndef DEMO_H
#define DEMO_H
unsigned char demo_waitKeyOrClick(uint32_t timeout);
char demo_waitAnimated(unsigned char ticks);
void demo_endDemo(char how, unsigned char far *palette);
void demo_clearDemoEntities(void);
void demo_showAgentStats(unsigned char gindex, unsigned char party, char flag,
                          unsigned char far *palette, unsigned char level);
void demo_populateArea(unsigned char party);
void demo_growBuildings(void);
void demo_shiftScreenColours(unsigned char far *palette);
void demo_drawTextRow(char far *text, unsigned char row);
void demo_drawCaption(char far *text, unsigned char row);
unsigned char run_demo(void);
void demo_placeDemoAgents(void);
#endif
