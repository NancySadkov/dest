/* Prototypes of ovc21_manage. */
#ifndef P21_H
#define P21_H
void manage_mapPartySlots(void);
void manage_openTalkWindow(void);
void manage_blitTalkWindow(void);
unsigned char manage_rollDice(unsigned char count, unsigned char sides);
void manage_rollStats(char_sheet_t far *sheet);
char far *manage_ordinalSuffix(int n);
unsigned char manage_effectiveLevel(char_sheet_t far *sheet);
unsigned char manage_hasAttackRank(char_sheet_t far *sheet);
char manage_attackRankChar(char_sheet_t far *sheet);
char far *manage_playerTitle(char_sheet_t far *sheet);
unsigned manage_meanPopularity(void);
void manage_blitLabelRight(char far *text, int x);
void manage_drawLabelEndingAt(char far *text, int x, unsigned char colour);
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
char far *litoa10(char far *buf, long n);
void manage_countPopulation(unsigned char party, unsigned char minLevel, unsigned char maxLevel,
                            int far *units, int far *population);
unsigned manage_countBuildings(unsigned char party, unsigned char structType,
                               unsigned far *level1, unsigned far *level2, unsigned far *level3,
                               unsigned far *building, unsigned far *building1,
                               unsigned far *building2, unsigned far *building3);
void manage_propertyScreen(unsigned char party);
void manage_highlightStructures(unsigned char party, int structType);
void manage_censusScreen(unsigned char party);
void manage_applyUnitFilter(unsigned char party, int band, char far *bandName);
#endif
