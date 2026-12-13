/* Prototypes of ovc21_manage. */
#ifndef P21_H
#define P21_H
void __cdecl16far manage_mapPartySlots(void);
void __cdecl16far manage_openTalkWindow(void);
void __cdecl16far manage_blitTalkWindow(void);
char __cdecl16far manage_rollDice(char count,char sides);
void __cdecl16far manage_rollStats(char_sheet_t *sheet,uint16_t arg2);
char * __cdecl16far manage_compute1(int n,uint16_t arg2);
byte __cdecl16far manage_compute2(char_sheet_t far *sheet);
byte __cdecl16far manage_compute3(char_sheet_t far *sheet);
byte __cdecl16far manage_compute4(char_sheet_t far *sheet);
void * __cdecl16far manage_playerTitle(char_sheet_t far *sheet);
uint __cdecl16far manage_meanPopularity(void);
void __cdecl16far manage_blitLabelRight(char far *text,int x);
void __cdecl16far manage_drawLabelEndingAt(char far *text,int x,uint16_t colour);
void __cdecl16far manage_drawStatPanel(char_sheet_t far *sheet);
byte __cdecl16far manage_statSelectable(byte statIndex,char_sheet_t *sheet);
uint16_t __cdecl16far abilitiesDlg(char_sheet_t *sheet);
uint16_t __cdecl16far alignmentDlg(char_sheet_t *sheet);
bool __cdecl16far uiPickGender(char_sheet_t *sheet);
undefined1 __cdecl16far manage_abilityModifier(byte abilityScore);
void __cdecl16far manage_rollHitPoints(char_sheet_t *sheet);
byte __cdecl16far chargen_switch(uint16_t index);
char_sheet_t * __cdecl16far chargen(void);
void __cdecl16far manage_showSettlementScreen(uint8_t partySlot);
void __cdecl16far manage_textHalflingCastle(void);
byte __cdecl16far manage_findFirstLeader(void);
byte __cdecl16far manage_findNextLeaderFor(byte partyIndex);
char far * __cdecl16far litoa10(char far *buf,long n);
void __cdecl16far manage_4d05_22cf_entry(byte charIndex,uint16_t minLevel,uint16_t maxLevel,uint16_t far *units,uint16_t far *population);
void manage_countEntitiesInRange(void);
void __cdecl16far manage_countEntitiesInRange2(void);
uint16_t __cdecl16far sub_OVC21_manage_c_23C2();
int __cdecl16far manage_structureStat(char partyIndex,char unitType,int far *gucA,int far *gucB,int far *gucC,int far *gucD,int far *gucE,int far *gucF,int far *gucG);
uint16_t __cdecl16far sub_OVC21_manage_c_24B1();
uint16_t __cdecl16far manage_findUnitRecord(void);
uint16_t __cdecl16far manage_formatNumber();
uint16_t __cdecl16far manage_sfxTypeMenu();
void __cdecl16far manage_highlightStructures(uint8_t partyIndex,int structType);
char * __cdecl16far manage_textTotalPopulation(byte charIndex);
void __cdecl16near manage_textAllProperty(uint16_t partyArg);
void __cdecl16far manage_applyUnitFilter(uint8_t partyIndex,uint16_t unitType,char far *unitName);
void manage_settlementScreen(byte partyIndex);
#endif
