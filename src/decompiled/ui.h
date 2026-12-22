/* Prototypes of ui. */
#ifndef UI_H
#define UI_H
void ui_waitTicks(int16_t ticks);
void ui_redrawPanel(void);
void update_pause_button(void);
void ui_flashArenaButton(void);
void ui_drawButtons(void);
void ui_drawLeaderPanel(void);
void toggle_pause(void);
void ui_drawMenuList(char far * far *items, int16_t count);
void ui_drawGold(unsigned char party);
void ui_drawButton(int16_t x, int16_t y, char far *label);
void ui_blitMenuEntry(char far * far *items, int16_t index);
void ui_startCrossBlit(void);
unsigned char ui_hitTestMenu(char far * far *items, uint16_t count);
unsigned char uiInputText(char far * far *items, int16_t count, char far *prompt, unsigned char flags);
unsigned char ui_choosePagedEntry(char far * far *items, int16_t count, char far *prompt, unsigned char far *page);
unsigned char ui_chooseFromList(char far * far *items, int16_t count, char far *prompt);
#endif
