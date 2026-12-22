/* Prototypes of land. */
#ifndef LAND_H
#define LAND_H
unsigned char land_landAcrossCell(int16_t x, int16_t y);
int16_t land_getUnitType(int16_t x, int16_t y);
int16_t land_getUnitIndex(int16_t x, int16_t y);
uint16_t land_nextPartyAt(int16_t partyMin, int16_t x, int16_t y, int16_t far *entityIndex);
unsigned char land_findEntityAt(int16_t x, int16_t y, int16_t far *found, unsigned char far *mixedParties,
                                 unsigned char preferredParty);
unsigned char land_choosePartyAt(int16_t x, int16_t y, int16_t far *entityIndex);
unsigned char land_cellWaterOrBridge(int16_t x, int16_t y);
unsigned char land_cellDeepWater(int16_t x, int16_t y);
unsigned char land_cellWater(int16_t x, int16_t y);
unsigned char land_bridgeNearWater(unsigned char bldType, int16_t x, int16_t y);
int32_t land_fundShare(unsigned char party);
int16_t land_rankPercent(unsigned char party);
int32_t land_availableGold(unsigned char party);
void land_payFromGold(unsigned char party, int32_t cost);
unsigned char land_cellFreeForBuilding(int16_t x, int16_t y);
unsigned char land_nextOutpostRank(void);
unsigned char land_arenaExists(unsigned char bldType);
void land_placementMenu(int16_t x, int16_t y, int16_t entityIndex, unsigned char partyChoice,
                         char allowPartyChange);
unsigned char land_rollMinerals(int16_t entityIndex);
void land_excavateMenu(char allowPartyChange, unsigned char bldType, int16_t entityIndex, int16_t x,
                        unsigned char far *onScreen);
unsigned char land_isPlural(int16_t count);
void land_treeMenu(char allowPartyChange, unsigned char bldType, int16_t entityIndex, int16_t x,
                    unsigned char far *onScreen);
unsigned char land_buildingAtColumn(int16_t far *x);
unsigned char land_waterLevelAt(int16_t x, int16_t y);
unsigned char land_scaleByLevel(unsigned char level, unsigned char value);
unsigned char land_showLandInfo(int16_t x, int16_t y);
unsigned char land_isPlayerParty(unsigned char party);
char far *land_costOrIncomeLabel(int16_t amount);
char far *land_fitText(char far *dest, char far *src, font_t far *font, uint16_t maxWidth,
                        char mode);
unsigned char land_wallAwayFromLand(char mode, int16_t x, int16_t y);
#endif
