/* Prototypes of ovc23_bldrec. */
#ifndef P23_H
#define P23_H
extern uint8_t CursorColTail[4];
void bldrec_updateCursorColumns(void);
unsigned char bldrec_tickRecordsAt(int x, int y, unsigned char faction);
unsigned char bldrec_isCursorCell(int x, int y);
int bldrec_buildingGroundLevel(int col, int bldType);
int bldrec_siteGroundLevel(int col, int width);
void bldrec_drawCursorRow(brect_t far *clip);
unsigned char bldrec_leftIsWide(int x, int y);
void bldrec_markCursorDirty(int x, int y);
unsigned char bldrec_linksInDir(int x, int y, unsigned char dir);
unsigned char bldrec_linksFlag20InDir(int x, int y, unsigned char dir);
void bldrec_updateLinkFlags(int x, int y);
void bldrec_placeBuilding(int x, int y, unsigned char bldType, unsigned char party);
void bldrec_removeRecord(int index);
void createConstructionRecord(unsigned char bldType, int x, int y, unsigned char far *onScreen,
                              unsigned char party, char mode);
void createConstructionRecordFar(unsigned char bldType, int x, int y, unsigned char far *onScreen,
                                 unsigned char party);
void bldrec_drawLargeSite(int x, int y, int rec, brect_t far *clip);
void bldrec_drawSite(int x, int y, int rec, brect_t far *clip);
int bldrec_findRecordAt(int x, int y);
void bldrec_checkAbandoned(int rec);
void bldrec_checkAllAbandoned(void);
unsigned char bldrec_placeJoined(int x, int y, unsigned char bldType, unsigned char party);
int bldrec_findDryColumn(int x, int y);
int bldrec_nearestDryColumn(int x, int y);
void bldrec_floodCell(int x, int y);
unsigned char bldrec_applyBuildBonus(unsigned char amount, unsigned char party, int rec);
unsigned alignUp4(int value);
#endif
