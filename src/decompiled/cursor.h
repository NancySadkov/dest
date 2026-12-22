/* Prototypes of cursor. */
#ifndef CURSOR_H
#define CURSOR_H
void miceRestoreArea(brect_t far *rect);
void miceSaveArea(uint16_t x, uint16_t y, brect_t far *rect);
void miceUpdate(void);
void miceBlitRect(brect_t far *rect);
void miceInit(void);
int16_t init2_pollMouse(int16_t far *mouseX, int16_t far *mouseY);
void init2_clearButtonLatches(void);
uint16_t init2_updateMouseButtons(void);
void clearMiceProcessed(void);
#endif
