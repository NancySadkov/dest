/* Prototypes of ovc02_draw. */
#ifndef P02_H
#define P02_H
void draw_menuRowBar(int16_t slot, uint16_t dstSeg);
void draw_updateRowBar(int16_t count, uint16_t dstSeg);
int16_t draw_slotCursorX(int16_t slot);
int16_t draw_slotCursorY(int16_t slot);
void draw_setCrossBlitPos(void);
uint16_t draw_sfxPan(int16_t x);
void draw_textTalkwin9Lbm(void);
void draw_crossBlitUnderMouse(void);
void draw_flushCrossBlit(void);
void draw_advanceRecordFrames(void);
void draw_redrawAll(void);
void draw_resetTextCycle(void);
uint16_t gameProcessKey(void);
uint16_t draw_waitForInput(void);
void draw_menuRowPanel(int16_t slot);
void draw_menuCursor(int16_t x, int16_t y);
void draw_toolbarLabels(void);
unsigned char draw_textArena(void);
void draw_freeRingBuffers(void);
char draw_isHotPixel(unsigned char colour);
void draw_pauseMenu(void);
char draw_pollConfirm(void);
#endif
