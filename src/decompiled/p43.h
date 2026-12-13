/* Prototypes of ovc43_fli. */
#ifndef P43_H
#define P43_H
char_sheet_t * __cdecl16far ovc43_walkSheetChain(uint32_t gindex,char_sheet_t *sheet,uint16_t sheetSeg);
void __cdecl16far ovc43_readSheetBlock(uint32_t gindex,uint16_t hnd,uint16_t sheetOfs,uint16_t sheetSeg);
char __cdecl16far ovc43_playFliFrames(uint16_t handle,uint16_t paletteOfs,uint16_t paletteSeg,byte delayTicks);
void __cdecl16far ovc43_playArchiveFli(far_t gfx,uint16_t paletteOfs,uint16_t paletteSeg,uint8_t delayTicks);
char __cdecl16far ovc43_playFli(uint16_t fileId,uint16_t paletteOfs,uint16_t paletteSeg);
#endif
