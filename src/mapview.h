/* Prototypes of mapview. */
#ifndef MAPVIEW_H
#define MAPVIEW_H
int16_t constr_getCellAtOffset(int16_t col, int16_t row);
unsigned char constr_getFlagsAtOffset(int16_t col, int16_t row);
int16_t constr_sampleCorner(int16_t col, int16_t row, int16_t far *cell);
int16_t constr_buildingAtOffset(int16_t col, int16_t row);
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
unsigned char constr_checkPlacement(int16_t x, int16_t y);
unsigned char constr_placementQuality(int16_t x, int16_t y);
#endif
