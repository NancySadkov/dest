/* Prototypes of ovc09_init. */
#ifndef P09_H
#define P09_H
void __cdecl16far init_drawMenuScreen(void);
char * __cdecl16far append_name_to_path(char far *path,char far *name);
char * __cdecl16far path_strip_tail_slash(char far *s, uint16_t arg2);
char * __cdecl16far ensure_tail_slash(char *s,uint16_t arg2);
void __cdecl16far chpath(char far *path, uint16_t arg2);
void __cdecl16far init_paths(void);
void __cdecl16far init_cfg_mice(void);
void __cdecl16far init_cfg(void);
void __cdecl16far init_game(void);
void __cdecl16far init_rebuildMapFlags(void);
void __cdecl16far init_textFilename(void);
void __cdecl16far init_initGUnits(void);
void __cdecl16far init_buffers(void);
void __cdecl16far init_computeMaxSquares(void);
uint __cdecl16far init_cellsFilled(int x,int y);
void __cdecl16far clearEntities(void);
void __cdecl16far freeLeaderData(void);
void __cdecl16far freeGameResources(void);
void __cdecl16far init_resetGameState(void);
uint __cdecl16far init_getMapCell(int x,int y,uint16_t arg3);
void __cdecl16far init_setMapCell(int x,int y,byte cell);
uint __cdecl16far init_getMapFlags(int x,int y);
int __cdecl16far init_sumMapCells2x2(int x,int y);
uint16_t __cdecl16far init_compute2(int x,int y,byte direction);
uint16_t __cdecl16far init_pickDirection(int16_t x,int16_t y,uint8_t dir,uint8_t *lastDir,uint8_t *sameDirCount);
void __cdecl16far init_flagCellEdges(int x,int y);
void __cdecl16far init_seedRandomEdges(void);
void __cdecl16far init_rebuildAllDirectionFlags(void);
void __cdecl16far init_grayscale_palette(void);
void __cdecl16far init_normalizeName(uint32_t s);
void __cdecl16far copyProtectionCheck(void);
#endif
