/* Prototypes of ovc08_init2. */
#ifndef P08_H
#define P08_H
void __cdecl16far miceRestoreArea(brect_t far *br, uint16_t arg2);
void __cdecl16far miceSaveArea(uint x,uint y,brect_t *br,uint16_t arg4);
void __cdecl16far miceUpdate(void);
void __cdecl16far miceBlitRect(brect_t *br,uint16_t arg2);
void __cdecl16far miceInit(void);
byte __cdecl16far init2_pollMouse(uint16_t *mouseX,uint16_t *mouseY,uint16_t arg3);
void __cdecl16far ovr_miceButton0PressStates_entry(void);
uint __cdecl16far init2_updateMouseButtons(void);
void __cdecl16far clearMiceProcessed(void);
#endif
