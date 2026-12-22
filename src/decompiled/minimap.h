/* Prototypes of minimap. */
#ifndef MINIMAP_H
#define MINIMAP_H
void __cdecl16far minimap_blitAnimFrame(void);
void __cdecl16far minimap_flashPalette(void);
unsigned char __cdecl16far minimap_readPixel(int16_t x, int16_t y, brect_t far *surface);
int16_t __cdecl16far minimap_cellAt(int16_t x, int16_t y);
int16_t __cdecl16far minimap_cellFlagsAt(int16_t x, int16_t y);
void __cdecl16far minimap_drawPanelEntitiesFiltered(void);
void __cdecl16far minimap_drawPanelEntities(void);
void __cdecl16far minimap_drawPanelLeaders(void);
void __cdecl16far minimap_drawCellBorder(int16_t x, int16_t y, unsigned char aboveBits,
                                       unsigned char cellBits, uint16_t seg);
void __cdecl16far minimap_drawCells(void);
void __cdecl16far minimap_drawWindowCell(int16_t x, int16_t y);
void __cdecl16far minimap_drawWindowEntities(void);
char __cdecl16far minimap_entityPassesFilter(int16_t i);
void __cdecl16far minimap_drawWindowEntitiesFiltered(void);
void __cdecl16far minimap_drawWindowLeaders(void);
void __cdecl16far minimap_drawTerrainPanel(void);
void __cdecl16far minimap_setGridOriginWindow(int16_t x, int16_t y, unsigned char force);
void __cdecl16far minimap_setGridOrigin(int16_t x, int16_t y, unsigned char force);
void __cdecl16far minimap_redrawPanelCells(void);
void __cdecl16far minimap_drawHighlightedUnits(void);
#endif
