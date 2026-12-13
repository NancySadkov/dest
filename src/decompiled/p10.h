/* Prototypes of ovc10_constr. */
#ifndef P10_H
#define P10_H
int constr_getCellAtOffset(int col, int row);
unsigned char constr_getFlagsAtOffset(int col, int row);
int constr_sampleCorner(int col, int row, int far *cell);
int constr_setHighlightAtOffset(int col, int row);
void constr_recomputeSmoothPrev(void);
void constr_redrawMap(void);
void blitRect(brect_t far *br);
void constr_blitRawToScreen(brect_t far *rect);
void constr_redrawBattleView(void);
unsigned char constr_compute1(unsigned char a, unsigned char b, unsigned char c,
                              unsigned char flags, unsigned char half);
unsigned char constr_compute2(unsigned char a, unsigned char b, unsigned char c,
                              unsigned char flags, unsigned char half);
void constr_drawSquare(brect_t far *clip);
void constr_blitRowObjects(brect_t far *rect);
void constr_drawPieceIcons(void);
void constr_flushDirtyRects(void);
void constr_redrawTiles(void);
void constr_drawBuildScreen(void);
void constr_drawTiles(void);
unsigned char constr_checkPlacement(int x, int y);
unsigned char constr_placementQuality(int x, int y);
#endif
