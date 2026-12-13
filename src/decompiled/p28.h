/* Prototypes of ovc28_ui. */
#ifndef P28_H
#define P28_H
void ovc28_waitTicks(int ticks);
void ovc28_redrawPanel(void);
void update_pause_button(void);
void ui_flashArenaButton(void);
void ovc28_drawButtons(void);
void ui_drawLeaderPanel(void);
void toggle_pause(void);
void ovc28_drawMenuList(char far * far *items, int count);
void ovc28_drawGold(unsigned char party);
void ovc28_drawButton(int x, int y, char far *label);
void ovc28_blitMenuEntry(char far * far *items, int index);
void ovc28_startCrossBlit(void);
unsigned char ovc28_hitTestMenu(char far * far *items, unsigned count);
unsigned char uiInputText(char far * far *items, int count, char far *prompt, unsigned char flags);
unsigned char ovc28_choosePagedEntry(char far * far *items, int count, char far *prompt, unsigned char far *page);
unsigned char ui_chooseFromList(char far * far *items, int count, char far *prompt);
#endif
