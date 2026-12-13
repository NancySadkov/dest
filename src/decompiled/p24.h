/* Prototypes of ovc24_entities. */
#ifndef P24_H
#define P24_H
void ovc24_markEngagedEntities(void);
char ovc24_combatLevel(int index);
void ovc24_resolveBattle(int index);
void ovc24_runBattles(uint8_t far *changed);
bool ovc24_strongholdLost(uint8_t leader);
void ovc24_checkStrongholds(void);
void ovc24_turnEntity(int index);
void ovc24_reassignLeaderUnits(uint8_t leader);
void ovc24_updateDisease(int index);
bool ovc24_cursorBattleHasFaction(unsigned x, int y, uint8_t faction);
#endif
