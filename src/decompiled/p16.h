/* Prototypes of ovc16_saveui. */
#ifndef P16_H
#define P16_H
uint16_t __cdecl16far uiReadKey2(void);
void __cdecl16far saveui_startCrossBlit(void);
void __cdecl16far saveui_drawRowPanel(far_t textTable,int rowIndex,int itemOffset);
uint16_t __cdecl16far saveui_hitTestRow(far_t textTable,int rowLimit,int itemOffset);
void __cdecl16far saveui_blitPanel(void);
void __cdecl16far saveui_blitRow(far_t gfx,char *text,byte *widths,uint *cursorX,int row);
void __cdecl16far saveui_blitEntries(far_t entries,int count);
uint16_t __cdecl16far uiMenuSub(char far *title,far_t items,uint16_t nitems,uint16_t defopt);
char * __cdecl16far uiReadString(char *textOfs,int textSeg,int row,char *gfxOfs,uint16_t gfxSeg,uint16_t arg6);
uint16_t __cdecl16far uiMenu(char far *title,far_t items,uint16_t nitems);
void __cdecl16far saveui_writeLine(int handle,char *text,int count);
char * __cdecl16far saveui_readLine(int fd);
uint __cdecl16far saveui_readSavesList(int entries,uint16_t entriesSeg);
void __cdecl16far saveui_writeSavesList(far_t entries,uint count);
void __cdecl16far saveui_freeLines(far_t entries,uint count);
char * __cdecl16far saveui_configureMessageDelay(void);
void __cdecl16far saveui_drawFontHandle(void);
void __cdecl16far saveui_drawCancel(void);
void __cdecl16far uiMainMenuLoop(void);
void __cdecl16far saveui_configureNewWorld(void);
int __cdecl16far saveui_parseNumber(char *str);
int __cdecl16far saveui_readNumberPrompt(char *prompt,int textSeg,int row);
#endif
