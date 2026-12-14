/* Prototypes of ovc16_saveui. */
#ifndef P16_H
#define P16_H
unsigned uiWaitKeyOrMouse(void);
void saveui_startCrossBlit(void);
void saveui_drawRowPanel(char far * far *rows, int row, int itemOffset);
unsigned char saveui_hitTestRow(char far * far *rows, int count, int itemOffset);
void saveui_blitPanel(void);
void saveui_blitRow(stg_t far *bg, char far *text, unsigned far *clearX, int row);
void saveui_blitEntries(char far * far *rows, int count);
unsigned char uiMenuSub(char far *title, char far * far *items, int nitems, unsigned char defopt);
char far *uiReadString(char far *prompt, int row, char far *initial);
unsigned char uiMenu(char far *title, char far * far *items, int nitems);
void saveui_writeLine(int fd, char far *text);
char far *saveui_readLine(int fd);
unsigned saveui_readSavesList(char far * far *names);
void saveui_writeSavesList(char far * far *names, unsigned count);
void saveui_freeLines(char far * far *names, unsigned count);
void saveui_configureMessageDelay(void);
void saveui_drawFontHandle(void);
void saveui_drawCancel(void);
void uiMainMenuLoop(void);
void saveui_configureNewWorld(void);
int saveui_parseNumber(char far *str);
int saveui_readNumberPrompt(char far *prompt, int row);
#endif
