/* Prototypes of ovc02_draw. */
#ifndef P02_H
#define P02_H
void __cdecl16far draw_menuRowBar(int menuItem,uint16_t dstSeg);
void __cdecl16far draw_updateRowBar(uint value,int dstSeg);
int __cdecl16far draw_compute1(int menuIndex);
int __cdecl16far draw_compute2(int menuIndex);
void __cdecl16far draw_setCrossBlitPos(void);
uint __cdecl16far draw_compute3(int x);
void __cdecl16far draw_textTalkwin9Lbm(void);
void __cdecl16far draw_crossBlitUnderMouse(void);
void __cdecl16far draw_flushCrossBlit(void);
void __cdecl16far draw_advanceRecordFrames(void);
void __cdecl16far draw_redrawAll(void);
void __cdecl16far draw_resetTextCycle(void);
uint16_t __cdecl16far gameProcessKey(void);
uint16_t __cdecl16far draw_waitForInput(void);
void __cdecl16far draw_menuRowPanel(int menuIndex);
void __cdecl16far draw_menuCursor(int x,int y);
void __cdecl16far draw_toolbarLabels(void);
bool __cdecl16far draw_textArena(void);
void __cdecl16far draw_freeRingBuffers(void);
uint16_t __cdecl16far draw_compute4(byte type);
void __cdecl16far draw_pauseMenu(void);
bool __cdecl16far draw_textProvidesMoreHousing(void);
#endif
