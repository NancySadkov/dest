/* Prototypes of ovc23_bldrec. */
#ifndef P23_H
#define P23_H
extern uint8_t CursorColTail[4];
void bldrec_updateCursorColumns(void);
unsigned char bldrec_tickRecordsAt(int16_t x, int16_t y, unsigned char faction);
unsigned char bldrec_isCursorCell(int16_t x, int16_t y);
int16_t bldrec_buildingGroundLevel(int16_t col, int16_t bldType);
int16_t bldrec_siteGroundLevel(int16_t col, int16_t width);
void bldrec_drawCursorRow(brect_t far *clip);
unsigned char bldrec_leftIsWide(int16_t x, int16_t y);
void bldrec_markCursorDirty(int16_t x, int16_t y);
unsigned char bldrec_linksInDir(int16_t x, int16_t y, unsigned char dir);
unsigned char bldrec_linksFlag20InDir(int16_t x, int16_t y, unsigned char dir);
void bldrec_updateLinkFlags(int16_t x, int16_t y);
void bldrec_placeBuilding(int16_t x, int16_t y, unsigned char bldType, unsigned char party);
void bldrec_removeRecord(int16_t index);
void createConstructionRecord(unsigned char bldType, int16_t x, int16_t y, unsigned char far *onScreen,
                              unsigned char party, char mode);
void createConstructionRecordFar(unsigned char bldType, int16_t x, int16_t y, unsigned char far *onScreen,
                                 unsigned char party);
void bldrec_drawLargeSite(int16_t x, int16_t y, int16_t rec, brect_t far *clip);
void bldrec_drawSite(int16_t x, int16_t y, int16_t rec, brect_t far *clip);
int16_t bldrec_findRecordAt(int16_t x, int16_t y);
void bldrec_checkAbandoned(int16_t rec);
void bldrec_checkAllAbandoned(void);
unsigned char bldrec_placeJoined(int16_t x, int16_t y, unsigned char bldType, unsigned char party);
int16_t bldrec_findDryColumn(int16_t x, int16_t y);
int16_t bldrec_nearestDryColumn(int16_t x, int16_t y);
void bldrec_floodCell(int16_t x, int16_t y);
unsigned char bldrec_applyBuildBonus(unsigned char amount, unsigned char party, int16_t rec);
uint16_t alignUp4(int16_t value);
#endif
