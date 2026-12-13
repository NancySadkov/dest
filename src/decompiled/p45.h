/* Prototypes of ovc45_unitinfo. */
#ifndef P45_H
#define P45_H
unsigned char ovc45_landAcrossCell(int x, int y);
int ovc45_getUnitType(int x, int y);
int ovc45_getUnitIndex(int x, int y);
unsigned ovc45_nextPartyAt(int partyMin, int x, int y, int far *entityIndex);
unsigned char ovc45_findEntityAt(int x, int y, unsigned far *found, unsigned char far *mixedParties,
                                 unsigned char preferredParty);
unsigned char ovc45_choosePartyAt(int x, int y, int far *entityIndex);
unsigned char ovc45_cellWaterOrBridge(int x, int y);
unsigned char ovc45_cellDeepWater(int x, int y);
unsigned char ovc45_cellWater(int x, int y);
unsigned char ovc45_bridgeNearWater(unsigned char bldType, int x, int y);
long ovc45_fundShare(unsigned char party);
int ovc45_rankPercent(unsigned char party);
long ovc45_availableGold(unsigned char party);
void ovc45_payFromGold(unsigned char party, long cost);
unsigned char ovc45_cellFreeForBuilding(int x, int y);
unsigned char ovc45_nextOutpostRank(void);
unsigned char ovc45_arenaExists(unsigned char bldType);
void ovc45_placementMenu(int x, int y, int entityIndex, unsigned char partyChoice,
                         char allowPartyChange);
unsigned char ovc45_rollMinerals(int entityIndex);
void ovc45_excavateMenu(char allowPartyChange, unsigned char bldType, int entityIndex, int x,
                        unsigned char far *onScreen);
unsigned char ovc45_isPlural(int count);
void ovc45_treeMenu(char allowPartyChange, unsigned char bldType, int entityIndex, int x,
                    unsigned char far *onScreen);
unsigned char ovc45_buildingAtColumn(int far *x);
unsigned char ovc45_waterLevelAt(int x, int y);
unsigned char ovc45_scaleByLevel(unsigned char level, unsigned char value);
unsigned char ovc45_showLandInfo(int x, int y);
unsigned char ovc45_isPlayerParty(unsigned char party);
char far *ovc45_costOrIncomeLabel(int amount);
char far *ovc45_fitText(char far *dest, char far *src, font_t far *font, unsigned maxWidth,
                        char mode);
unsigned char ovc45_wallAwayFromLand(char mode, int x, int y);
#endif
