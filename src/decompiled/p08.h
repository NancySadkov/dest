/* Prototypes of ovc08_init2. */
#ifndef P08_H
#define P08_H
void miceRestoreArea(brect_t far *rect);
void miceSaveArea(unsigned x, unsigned y, brect_t far *rect);
void miceUpdate(void);
void miceBlitRect(brect_t far *rect);
void miceInit(void);
int init2_pollMouse(int far *mouseX, int far *mouseY);
void ovr_miceButton0PressStates_entry(void);
unsigned init2_updateMouseButtons(void);
void clearMiceProcessed(void);
#endif
