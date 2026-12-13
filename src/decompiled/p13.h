/* Prototypes of ovc13_panel. */
#ifndef P13_H
#define P13_H
void __cdecl16far ovc13_blitAnimFrame(void);
void __cdecl16far ovc13_flashPalette(void);
uint16_t __cdecl16far ovc13_readPixel(int16_t screenX,int16_t screenY,brect_t *surface);
int __cdecl16far ovc13_cellAt(int x,int y);
short __cdecl16far ovc13_cellFlagsAt(int x,int y);
void __cdecl16far ovc13_drawPanelEntitiesAll(void);
void __cdecl16far ovc13_drawPanelEntities(void);
void __cdecl16far ovc13_drawPanelLeaders(void);
void __cdecl16far ovc13_compute2(int x,int y,byte upperMask,byte lowerMask,uint16_t seg);
void __cdecl16far ovc13_drawCells(void);
void __cdecl16far ovc13_drawPanelCell(int x,int y);
void __cdecl16far ovc13_drawWindowBars(void);
int __cdecl16far ovc13_unitPassesFilter(int entityIndex);
void __cdecl16far ovc13_drawWindowEntities(void);
void __cdecl16far ovc13_drawPanelHighlight(void);
void __cdecl16far ovc13_drawTerrainPanel(void);
void __cdecl16far ovc13_setGridOriginWindow(int x,int y,char force);
void __cdecl16far ovc13_setGridOrigin(int x,int y,char force);
void __cdecl16far ovc13_redrawPanelCells(void);
void __cdecl16far ovc13_drawHighlightedUnits(void);
#endif
