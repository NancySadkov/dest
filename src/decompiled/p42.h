/* Prototypes of ovc42_demo. */
#ifndef P42_H
#define P42_H
unsigned char ovc42_waitKeyOrClick(unsigned long timeout);
char ovc42_waitAnimated(unsigned char ticks);
void ovc42_endDemo(char how, unsigned char far *palette);
void ovc42_clearDemoEntities(void);
void ovc42_showAgentStats(unsigned char gindex, unsigned char party, char flag,
                          unsigned char far *palette, unsigned char level);
void ovc42_populateArea(unsigned char party);
void ovc42_growBuildings(void);
void ovc42_shiftScreenColours(unsigned char far *palette);
void ovc42_drawTextRow(char far *text, unsigned char row);
void ovc42_drawCaption(char far *text, unsigned char row);
unsigned char run_demo(void);
void ovc42_placeDemoAgents(void);
#endif
