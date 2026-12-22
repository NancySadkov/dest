/* Prototypes of battle. */
#ifndef BATTLE_H
#define BATTLE_H
void battle_markEngagedEntities(void);
char battle_combatLevel(int16_t index);
void battle_resolveBattle(int16_t index);
void battle_runBattles(uint8_t far *changed);
bool battle_strongholdLost(uint8_t leader);
void battle_checkStrongholds(void);
void battle_wearWeapon(int16_t index);
void battle_reassignLeaderUnits(uint8_t leader);
void battle_updateDisease(int16_t index);
bool battle_cursorBattleHasFaction(uint16_t x, int16_t y, uint8_t faction);
#endif
