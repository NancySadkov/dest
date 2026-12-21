/* Prototypes of ovc45_unitinfo. */
#ifndef P45_H
#define P45_H
unsigned char ovc45_landAcrossCell(int16_t x, int16_t y);
int16_t ovc45_getUnitType(int16_t x, int16_t y);
int16_t ovc45_getUnitIndex(int16_t x, int16_t y);
uint16_t ovc45_nextPartyAt(int16_t partyMin, int16_t x, int16_t y, int16_t far *entityIndex);
unsigned char ovc45_findEntityAt(int16_t x, int16_t y, int16_t far *found, unsigned char far *mixedParties,
                                 unsigned char preferredParty);
unsigned char ovc45_choosePartyAt(int16_t x, int16_t y, int16_t far *entityIndex);
unsigned char ovc45_cellWaterOrBridge(int16_t x, int16_t y);
unsigned char ovc45_cellDeepWater(int16_t x, int16_t y);
unsigned char ovc45_cellWater(int16_t x, int16_t y);
unsigned char ovc45_bridgeNearWater(unsigned char bldType, int16_t x, int16_t y);
int32_t ovc45_fundShare(unsigned char party);
int16_t ovc45_rankPercent(unsigned char party);
int32_t ovc45_availableGold(unsigned char party);
void ovc45_payFromGold(unsigned char party, int32_t cost);
unsigned char ovc45_cellFreeForBuilding(int16_t x, int16_t y);
unsigned char ovc45_nextOutpostRank(void);
unsigned char ovc45_arenaExists(unsigned char bldType);
void ovc45_placementMenu(int16_t x, int16_t y, int16_t entityIndex, unsigned char partyChoice,
                         char allowPartyChange);
unsigned char ovc45_rollMinerals(int16_t entityIndex);
void ovc45_excavateMenu(char allowPartyChange, unsigned char bldType, int16_t entityIndex, int16_t x,
                        unsigned char far *onScreen);
unsigned char ovc45_isPlural(int16_t count);
void ovc45_treeMenu(char allowPartyChange, unsigned char bldType, int16_t entityIndex, int16_t x,
                    unsigned char far *onScreen);
unsigned char ovc45_buildingAtColumn(int16_t far *x);
unsigned char ovc45_waterLevelAt(int16_t x, int16_t y);
unsigned char ovc45_scaleByLevel(unsigned char level, unsigned char value);
unsigned char ovc45_showLandInfo(int16_t x, int16_t y);
unsigned char ovc45_isPlayerParty(unsigned char party);
char far *ovc45_costOrIncomeLabel(int16_t amount);
char far *ovc45_fitText(char far *dest, char far *src, font_t far *font, uint16_t maxWidth,
                        char mode);
unsigned char ovc45_wallAwayFromLand(char mode, int16_t x, int16_t y);
#endif
