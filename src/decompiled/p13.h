/* Prototypes of ovc13_panel. */
#ifndef P13_H
#define P13_H
void __cdecl16far ovc13_blitAnimFrame(void);
void __cdecl16far ovc13_flashPalette(void);
unsigned char __cdecl16far ovc13_readPixel(int x, int y, brect_t far *surface);
int __cdecl16far ovc13_cellAt(int x, int y);
int __cdecl16far ovc13_cellFlagsAt(int x, int y);
void __cdecl16far ovc13_drawPanelEntitiesFiltered(void);
void __cdecl16far ovc13_drawPanelEntities(void);
void __cdecl16far ovc13_drawPanelLeaders(void);
void __cdecl16far ovc13_drawCellBorder(int x, int y, unsigned char aboveBits,
                                       unsigned char cellBits, unsigned seg);
void __cdecl16far ovc13_drawCells(void);
void __cdecl16far ovc13_drawWindowCell(int x, int y);
void __cdecl16far ovc13_drawWindowEntities(void);
char __cdecl16far ovc13_entityPassesFilter(int i);
void __cdecl16far ovc13_drawWindowEntitiesFiltered(void);
void __cdecl16far ovc13_drawWindowLeaders(void);
void __cdecl16far ovc13_drawTerrainPanel(void);
void __cdecl16far ovc13_setGridOriginWindow(int x, int y, unsigned char force);
void __cdecl16far ovc13_setGridOrigin(int x, int y, unsigned char force);
void __cdecl16far ovc13_redrawPanelCells(void);
void __cdecl16far ovc13_drawHighlightedUnits(void);
#endif
