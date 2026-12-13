/* Prototypes of ovc03_font. */
#ifndef P03_H
#define P03_H
void __cdecl16far stshCopyFontChar(uint8_t *src,uint8_t *dst,int16_t width,int16_t count);
far_t * __cdecl16far stshProcessFontSub(far_t *__return_storage_ptr__,far_t hndl,uint16_t arg3);
far_t * __cdecl16far stshProcessFont(far_t *__return_storage_ptr__,int16_t file_id);
void __cdecl16far blitLetter(char ch,byte far *widths,uint8_t color);
uint8_t __cdecl16far fontChWidth(uint8_t far *widths,char ch);
int __cdecl16far blitText(char far *text,byte far *widths,uint16_t term,uint8_t color);
uint __cdecl16far blitLabel(char far *text,byte far *widths,uint16_t term,uint8_t color);
int __cdecl16far font_textWidth(char far *text, char far *font, uint16_t arg3, uint16_t arg4, uint16_t arg5);
uint16_t __cdecl16far inputUpdate(ulong msg_delay);
uint __cdecl16far font_waitMessage(byte msgDelay);
void __cdecl16far drawTextAt(char *txt,uint16_t dst,uint16_t arg3);
void __cdecl16far drawAnimTextAt(char *text,uint16_t dst);
void __cdecl16far say(char *msg,uint16_t arg2);
void __cdecl16far resetTextBlitCycle(void);
void __cdecl16far uiNotify(char *msg,uint16_t dst,uint16_t arg3);
#endif
