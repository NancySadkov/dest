/* Prototypes of ovc10_constr. */
#ifndef P10_H
#define P10_H
int constr_getCellAtOffset(int col, int row);
unsigned char constr_getFlagsAtOffset(int col, int row);
int constr_sampleCorner(int col, int row, int far *cell);
int constr_buildingAtOffset(int col, int row);
void constr_computeViewBaseHeight(void);
void constr_redrawMap(void);
void blitRect(brect_t far *br);
void constr_blitRawToScreen(brect_t far *rect);
void constr_redrawBattleView(void);
unsigned char constr_shadeTriangle(unsigned char a, unsigned char b, unsigned char c,
                              unsigned char flags, unsigned char half);
unsigned char constr_shadeFrontTriangle(unsigned char a, unsigned char b, unsigned char c,
                              unsigned char flags, unsigned char half);
void constr_drawFrontRow(brect_t far *clip);
void constr_blitRowObjects(brect_t far *rect);
void constr_drawMapView(void);
void constr_flushDirtyRects(void);
void constr_redrawBandView(void);
void constr_drawBuildScreen(void);
void constr_drawBandView(void);
unsigned char constr_checkPlacement(int x, int y);
unsigned char constr_placementQuality(int x, int y);
#endif
