/* Prototypes of ovc40_palette. */
#ifndef P40_H
#define P40_H
void __cdecl16far setSeasonPalette(far_t palette);
stg_tmp_t * __cdecl16far ovc40_loadBackdropRecord(byte backdropIndex);
void __cdecl16far ovc40_loadSeasonPalette(char useVgaPalette);
void __cdecl16far ovc40_drawBackdrop(byte backdropIndex,int scrollOffset,brect_t *rect);
void __cdecl16far ovc40_flushInput(void);
char __cdecl16far ovc40_showBackdropScreen(char backdropIndex,char *capTextOfs,uint16_t capTextSeg,char *textOfs,uint16_t textSeg,byte formatIndex,uint16_t arg7,uint16_t arg8,uint16_t arg9,uint16_t arg10);
#endif
