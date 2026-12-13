/* Prototypes of ovc28_ui. */
#ifndef P28_H
#define P28_H
void __cdecl16far ovc28_waitTicks(int ticks);
void __cdecl16far ovc28_redrawPanel(void);
void __cdecl16far update_pause_button(void);
void __cdecl16far ovc28_blitButton(void);
void __cdecl16far ovc28_drawButtons(void);
void __cdecl16far ovc28_textHalflingCastle(void);
void __cdecl16far toggle_pause(void);
void __cdecl16far ovc28_drawMenuList(far_t entries,int count);
void __cdecl16far ovc28_drawGold(byte partyIndex);
void __cdecl16far ovc28_drawButton(int x,int y,char *label);
void __cdecl16far ovc28_blitMenuEntry(far_t entries,int index);
void __cdecl16far ovc28_startCrossBlit(void);
uint16_t __cdecl16far ovc28_hitTestMenu(far_t entries,uint count);
char * __cdecl16far uiInputText(far_t entries,uint16_t count,far_t hint,uint8_t flags,uint16_t arg5);
char * __cdecl16far ovc28_choosePagedEntry(far_t entries,uint16_t count,far_t hint,uint8_t *pageOut,uint16_t arg5,uint16_t arg6);
void __cdecl16far ovc28_compute2(far_t entries,uint16_t count,far_t hint,uint16_t arg4,uint16_t arg5);
#endif
