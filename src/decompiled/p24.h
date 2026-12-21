/* Prototypes of ovc24_entities. */
#ifndef P24_H
#define P24_H
void ovc24_markEngagedEntities(void);
char ovc24_combatLevel(int16_t index);
void ovc24_resolveBattle(int16_t index);
void ovc24_runBattles(uint8_t far *changed);
bool ovc24_strongholdLost(uint8_t leader);
void ovc24_checkStrongholds(void);
void ovc24_wearWeapon(int16_t index);
void ovc24_reassignLeaderUnits(uint8_t leader);
void ovc24_updateDisease(int16_t index);
bool ovc24_cursorBattleHasFaction(uint16_t x, int16_t y, uint8_t faction);
#endif
