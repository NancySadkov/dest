/* Prototypes of ovc09_init. */
#ifndef P09_H
#define P09_H
void init_drawMenuScreen(void);
char far *append_name_to_path(char far *path, char far *name);
char far *path_strip_tail_slash(char far *s);
char far *ensure_tail_slash(char far *s);
void chpath(char far *path);
void init_paths(void);
void init_cfg_mice(void);
void init_cfg(void);
void init_game(void);
void init_rebuildMapFlags(void);
void init_generateMap(void);
void init_initGUnits(void);
void init_buffers(void);
void init_computeMaxSquares(void);
unsigned char init_cellsFilled(int x, int y);
void clearEntities(void);
void freeLeaderData(void);
void freeGameResources(void);
void init_resetGameState(void);
unsigned char init_getMapCell(int x, int y);
void init_setMapCell(int x, int y, unsigned char height);
unsigned char init_getMapFlags(int x, int y);
int init_sumMapCells2x2(int x, int y);
unsigned char init_riverCanEnter(int x, int y, unsigned char dir);
unsigned char init_pickDirection(int x, int y, unsigned char dir, unsigned char far *lastTurn,
                                 unsigned char far *sameTurns);
void init_flagCellEdges(int x, int y);
void init_carveRivers(void);
void init_rebuildAllDirectionFlags(void);
void init_grayscale_palette(void);
void init_normalizeName(char far *s);
void copyProtectionCheck(void);
#endif
