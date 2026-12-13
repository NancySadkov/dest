/* Prototypes of ovc02_draw. */
#ifndef P02_H
#define P02_H
void draw_menuRowBar(int slot, unsigned dstSeg);
void draw_updateRowBar(int count, unsigned dstSeg);
int draw_slotCursorX(int slot);
int draw_slotCursorY(int slot);
void draw_setCrossBlitPos(void);
unsigned draw_sfxPan(int x);
void draw_textTalkwin9Lbm(void);
void draw_crossBlitUnderMouse(void);
void draw_flushCrossBlit(void);
void draw_advanceRecordFrames(void);
void draw_redrawAll(void);
void draw_resetTextCycle(void);
unsigned gameProcessKey(void);
unsigned draw_waitForInput(void);
void draw_menuRowPanel(int slot);
void draw_menuCursor(int x, int y);
void draw_toolbarLabels(void);
unsigned char draw_textArena(void);
void draw_freeRingBuffers(void);
char draw_isHotPixel(unsigned char colour);
void draw_pauseMenu(void);
char draw_pollConfirm(void);
#endif
