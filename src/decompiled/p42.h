/* Prototypes of ovc42_demo. */
#ifndef P42_H
#define P42_H
char * __cdecl16far ovc42_textProvidesMoreHousing(uint32_t timeoutTicks);
void __cdecl16far ovc42_endDemo(char exitCode,int paletteOfs,int paletteSeg);
void __cdecl16far ovc42_clearDemoEntities(void);
void __cdecl16far ovc42_showAgentStats(byte gindex,uint8_t partyIndex,char flag,far_t cmap,byte level);
void __cdecl16far ovc42_populateArea(byte partyIndex);
void __cdecl16far ovc42_stampFootprints(void);
void __cdecl16far ovc42_copy1(char *buf);
void __cdecl16far ovc42_drawTextRow(char *text,byte row);
void __cdecl16far ovc42_drawCaption(char *text,byte row,uint16_t arg3);
uint16_t __cdecl16far run_demo(void);
void __cdecl16far ovc42_placeDemoAgents(void);
#endif
