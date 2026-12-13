/* Prototypes of ovc10_constr. */
#ifndef P10_H
#define P10_H
int __cdecl16far constr_getCellAtOffset(int dx,int dy);
uint16_t __cdecl16far constr_getFlagsAtOffset(int dx,int dy);
byte __cdecl16far constr_setHighlightAtOffset(int dx,int dy,uint16_t arg3);
void __cdecl16far constr_recomputeSmoothPrev(void);
void __cdecl16far constr_redrawMap(void);
void __cdecl16far blitRect(brect_t *br,uint16_t arg2);
void __cdecl16far constr_blitRawToScreen(brect_t far *rect);
void __cdecl16far constr_redrawBattleView(void);
uint16_t __cdecl16far constr_compute1(uint8_t cornerA,uint8_t cornerB,uint8_t cornerC,byte flags,byte bit,uint16_t arg6,uint16_t arg7,uint16_t arg8);
uint16_t __cdecl16far constr_compute2(uint8_t cornerA,uint8_t cornerB,uint8_t cornerC,byte flags,byte bit);
void __cdecl16far constr_drawSquare(uint16_t rect,uint16_t type,uint16_t arg3);
void __cdecl16far constr_blitRowObjects(brect_t *rect,uint16_t type);
void __cdecl16far constr_drawPieceIcons(void);
void __cdecl16far constr_flushDirtyRects(void);
void __cdecl16far constr_redrawTiles(void);
void __cdecl16far constr_drawBuildScreen(void);
void __cdecl16far constr_drawTiles(void);
uint __cdecl16far constr_placementQuality(int x,int y);
#endif
