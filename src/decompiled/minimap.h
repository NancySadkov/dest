/* Prototypes of minimap. */
#ifndef MINIMAP_H
#define MINIMAP_H
void __cdecl16far ovc13_blitAnimFrame(void);
void __cdecl16far ovc13_flashPalette(void);
unsigned char __cdecl16far ovc13_readPixel(int16_t x, int16_t y, brect_t far *surface);
int16_t __cdecl16far ovc13_cellAt(int16_t x, int16_t y);
int16_t __cdecl16far ovc13_cellFlagsAt(int16_t x, int16_t y);
void __cdecl16far ovc13_drawPanelEntitiesFiltered(void);
void __cdecl16far ovc13_drawPanelEntities(void);
void __cdecl16far ovc13_drawPanelLeaders(void);
void __cdecl16far ovc13_drawCellBorder(int16_t x, int16_t y, unsigned char aboveBits,
                                       unsigned char cellBits, uint16_t seg);
void __cdecl16far ovc13_drawCells(void);
void __cdecl16far ovc13_drawWindowCell(int16_t x, int16_t y);
void __cdecl16far ovc13_drawWindowEntities(void);
char __cdecl16far ovc13_entityPassesFilter(int16_t i);
void __cdecl16far ovc13_drawWindowEntitiesFiltered(void);
void __cdecl16far ovc13_drawWindowLeaders(void);
void __cdecl16far ovc13_drawTerrainPanel(void);
void __cdecl16far ovc13_setGridOriginWindow(int16_t x, int16_t y, unsigned char force);
void __cdecl16far ovc13_setGridOrigin(int16_t x, int16_t y, unsigned char force);
void __cdecl16far ovc13_redrawPanelCells(void);
void __cdecl16far ovc13_drawHighlightedUnits(void);
#endif
