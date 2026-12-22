/* Prototypes of fight. */
#ifndef FIGHT_H
#define FIGHT_H
char far *fight_pluralSuffix(int16_t count);
char far *fight_pluralSuffixCopy(int16_t count);
void fight_checkLevelUp(entity_t far *e);
void fight_awardKillXp(entity_t far *victim, uint8_t count, entity_t far *killer);
void fight_markAgentDead(agnt_t far *agnt);
void fight_killAgent(agnt_t far *agnt);
void fight_advanceAnimFrame(agnt_t far *agnt);
void fight_removeAgent(int16_t index, int16_t notify);
char far *fight_slotClassName(uint8_t slot, int16_t count);
char far *fight_isAre(int16_t count);
void fight_unitStatusText(uint8_t slot);
void fight_debugDumpGrids(void);
bool fight_defeatAgent(agnt_t far *attacker, agnt_t far *victim);
void fight_debugStoneAgent(void);
void fight_blastNearbyAgents(int16_t index);
void fight_placeTargetOf(int16_t index);
uint8_t fight_turnUndeadTarget(uint8_t rank, uint8_t level);
uint8_t fight_rollTurnedLevels(uint8_t rank, uint8_t level);
bool fight_canDestroyUndead(uint8_t rank, uint8_t level);
bool fight_turnUndead(agnt_t far *agnt);
void fight_debugCycleBuilding(char delta);
void dbgCycleEntityKind(void);
void fight_redrawGameScreen(char playSound);
void fight_enterLeaderView(void);
void fight_scrollBackdrop(uint8_t dir, uint8_t coarse);
void fight_toggleBattleMode(void);
void fight_closeMenu(void);
void uiMainMenu(void);
void fight_initIndexPerms(void);
void fight_removeIndexPerm(int16_t removed);
void fight_redrawMenuRow(int16_t row);
bool fight_applyDamage(agnt_t far *source, agnt_t far *victim, int16_t damage);
void fight_castCureSpell(agnt_t far *caster, int16_t targetIndex);
void fight_specialAttack(agnt_t far *agnt, int16_t targetIndex);
void fight_resolveSpecialAttack(agnt_t far *agnt, int16_t targetIndex);
void fight_debugDefeatEnemies(void);
uint32_t fight_xpValue(entity_t far *e);
#endif
