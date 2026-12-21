/* Prototypes of ovc21_manage. */
#ifndef P21_H
#define P21_H
void manage_mapPartySlots(void);
void manage_openTalkWindow(void);
void manage_blitTalkWindow(void);
unsigned char manage_rollDice(unsigned char count, unsigned char sides);
void manage_rollStats(char_sheet_t far *sheet);
char far *manage_ordinalSuffix(int16_t n);
unsigned char manage_effectiveLevel(char_sheet_t far *sheet);
unsigned char manage_hasAttackRank(char_sheet_t far *sheet);
char manage_attackRankChar(char_sheet_t far *sheet);
char far *manage_playerTitle(char_sheet_t far *sheet);
uint16_t manage_meanPopularity(void);
void manage_blitLabelRight(char far *text, int16_t x);
void manage_drawLabelEndingAt(char far *text, int16_t x, unsigned char colour);
void manage_drawStatPanel(char_sheet_t far *sheet);
unsigned char manage_statSelectable(unsigned char stat, char_sheet_t far *sheet);
unsigned char abilitiesDlg(char_sheet_t far *sheet);
unsigned char alignmentDlg(char_sheet_t far *sheet);
unsigned char uiPickGender(char_sheet_t far *sheet);
signed char manage_abilityModifier(unsigned char score);
void manage_rollHitPoints(char_sheet_t far *sheet);
unsigned char manage_classUnitType(unsigned char cls);
char_sheet_t far *chargen(void);
void manage_showSettlementScreen(unsigned char slot);
void manage_leaderMenu(void);
unsigned char manage_findFirstLeader(void);
unsigned char manage_findNextLeaderFor(unsigned char party);
void manage_settlementScreen(unsigned char party);
char far *litoa10(char far *buf, int32_t n);
void manage_countPopulation(unsigned char party, unsigned char minLevel, unsigned char maxLevel,
                            int16_t far *units, int16_t far *population);
uint16_t manage_countBuildings(unsigned char party, unsigned char structType,
                               uint16_t far *level1, uint16_t far *level2, uint16_t far *level3,
                               uint16_t far *building, uint16_t far *building1,
                               uint16_t far *building2, uint16_t far *building3);
void manage_propertyScreen(unsigned char party);
void manage_highlightStructures(unsigned char party, int16_t structType);
void manage_censusScreen(unsigned char party);
void manage_applyUnitFilter(unsigned char party, int16_t band, char far *bandName);
#endif
