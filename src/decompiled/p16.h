/* Prototypes of ovc16_saveui. */
#ifndef P16_H
#define P16_H
uint16_t uiWaitKeyOrMouse(void);
void saveui_startCrossBlit(void);
void saveui_drawRowPanel(char far * far *rows, int16_t row, int16_t itemOffset);
unsigned char saveui_hitTestRow(char far * far *rows, int16_t count, int16_t itemOffset);
void saveui_blitPanel(void);
void saveui_blitRow(stg_t far *bg, char far *text, uint16_t far *clearX, int16_t row);
void saveui_blitEntries(char far * far *rows, int16_t count);
unsigned char uiMenuSub(char far *title, char far * far *items, int16_t nitems, unsigned char defopt);
char far *uiReadString(char far *prompt, int16_t row, char far *initial);
unsigned char uiMenu(char far *title, char far * far *items, int16_t nitems);
void saveui_writeLine(int16_t fd, char far *text);
char far *saveui_readLine(int16_t fd);
uint16_t saveui_readSavesList(char far * far *names);
void saveui_writeSavesList(char far * far *names, uint16_t count);
void saveui_freeLines(char far * far *names, uint16_t count);
void saveui_configureMessageDelay(void);
void saveui_drawFontHandle(void);
void saveui_drawCancel(void);
void uiMainMenuLoop(void);
void saveui_configureNewWorld(void);
int16_t saveui_parseNumber(char far *str);
int16_t saveui_readNumberPrompt(char far *prompt, int16_t row);
#endif
