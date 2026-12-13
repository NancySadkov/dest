/* Prototypes of ovc50_textui. */
#ifndef P50_H
#define P50_H
void __cdecl16far ovc50_blitWrappedText(char *text,uint16_t widths);
void __cdecl16far ovc50_loadTextGfx(byte gfxIndex);
void __cdecl16far ovc50_runTextUi(void);
#endif
